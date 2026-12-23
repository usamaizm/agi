#include "action_gateway.h"

#include <stdio.h>
#include <string.h>

void action_gateway_init(
    ActionGateway *gateway,
    PermissionManager *permissions,
    SandboxPolicy *sandbox,
    ApprovalManager *approvals,
    CircuitBreaker *circuit,
    RateLimiter *limiter,
    IdempotencyStore *idempotency,
    TraceContext *trace,
    uint64_t *now_ms) {
    if (!gateway) {
        return;
    }

    memset(gateway, 0, sizeof(*gateway));
    gateway->permissions = permissions;
    gateway->sandbox = sandbox;
    gateway->approvals = approvals;
    gateway->circuit = circuit;
    gateway->limiter = limiter;
    gateway->idempotency = idempotency;
    gateway->trace = trace;
    gateway->now_ms = now_ms;
}

static bool scoped_idempotency_key(
    const ActionGatewayRequest *request, char *output, size_t output_size) {
    const char *parts[4];
    size_t i, offset = 0;
    if (!request || !output || output_size == 0) return false;
    parts[0] = request->requester;
    parts[1] = request->action;
    parts[2] = request->resource;
    parts[3] = request->idempotency_key;
    for (i = 0; i < 4; ++i) {
        size_t length;
        int prefix_length;
        if (!parts[i] || !parts[i][0]) return false;
        length = strlen(parts[i]);
        if ((i < 3 && length >= ACTION_GATEWAY_TEXT) ||
            (i == 3 && length >= IDEMPOTENCY_KEY))
            return false;
        prefix_length = snprintf(output + offset, output_size - offset,
                                 "%zu:", length);
        if (prefix_length < 0 ||
            (size_t)prefix_length >= output_size - offset)
            return false;
        offset += (size_t)prefix_length;
        if (length + 2 > output_size - offset) return false;
        memcpy(output + offset, parts[i], length);
        offset += length;
        output[offset++] = '|';
    }
    output[offset - 1] = '\0';
    return true;
}

bool action_gateway_record_denial(ActionGateway *gateway,
                                  ActionGatewayDenialReason reason) {
    if (!gateway || reason <= ACTION_GATEWAY_DENIAL_NONE ||
        reason >= ACTION_GATEWAY_DENIAL_REASON_COUNT) {
        return false;
    }
    if (gateway->denied < UINT64_MAX) gateway->denied++;
    if (gateway->denial_reasons[reason] < UINT64_MAX)
        gateway->denial_reasons[reason]++;
    gateway->last_denial_reason = reason;
    return true;
}

static bool deny(ActionGateway *gateway, ActionGatewayDenialReason reason) {
    (void)action_gateway_record_denial(gateway, reason);
    return false;
}

uint64_t action_gateway_denial_count(const ActionGateway *gateway,
                                     ActionGatewayDenialReason reason) {
    if (!gateway || reason <= ACTION_GATEWAY_DENIAL_NONE ||
        reason >= ACTION_GATEWAY_DENIAL_REASON_COUNT) {
        return 0;
    }
    return gateway->denial_reasons[reason];
}

ActionGatewayDenialReason action_gateway_last_denial_reason(
    const ActionGateway *gateway) {
    return gateway ? gateway->last_denial_reason : ACTION_GATEWAY_DENIAL_NONE;
}

const char *action_gateway_denial_reason_name(ActionGatewayDenialReason reason) {
    switch (reason) {
    case ACTION_GATEWAY_DENIAL_NONE: return "none";
    case ACTION_GATEWAY_DENIAL_INVALID_REQUEST: return "invalid_request";
    case ACTION_GATEWAY_DENIAL_PERMISSION: return "permission";
    case ACTION_GATEWAY_DENIAL_SANDBOX: return "sandbox";
    case ACTION_GATEWAY_DENIAL_APPROVAL: return "approval";
    case ACTION_GATEWAY_DENIAL_CIRCUIT_OPEN: return "circuit_open";
    case ACTION_GATEWAY_DENIAL_RATE_LIMIT: return "rate_limit";
    case ACTION_GATEWAY_DENIAL_IDEMPOTENCY_INVALID: return "idempotency_invalid";
    case ACTION_GATEWAY_DENIAL_IDEMPOTENCY_REJECTED: return "idempotency_rejected";
    case ACTION_GATEWAY_DENIAL_REPLAY_UNAVAILABLE: return "replay_unavailable";
    case ACTION_GATEWAY_DENIAL_IDEMPOTENCY_RECORD_FAILED:
        return "idempotency_record_failed";
    case ACTION_GATEWAY_DENIAL_EXECUTION_FAILED: return "execution_failed";
    case ACTION_GATEWAY_DENIAL_ALLOWLIST: return "allowlist";
    case ACTION_GATEWAY_DENIAL_REASON_COUNT: return "unknown";
    }
    return "unknown";
}

bool action_gateway_execute(
    ActionGateway *gateway,
    const ActionGatewayRequest *request,
    ActionGatewayExecuteFn execute,
    void *context,
    char *result,
    size_t result_size) {
    if (!gateway || !request || !execute || !result || result_size == 0 ||
        !request->requester || !request->action || !request->resource ||
        !gateway->now_ms) {
        return deny(gateway, ACTION_GATEWAY_DENIAL_INVALID_REQUEST);
    }

    result[0] = '\0';
    const uint64_t now = *gateway->now_ms;

    if (!gateway->permissions ||
        !permission_manager_check(gateway->permissions, request->permission,
                                  request->resource)) {
        return deny(gateway, ACTION_GATEWAY_DENIAL_PERMISSION);
    }
    if (!gateway->sandbox ||
        !sandbox_policy_authorize(gateway->sandbox, request->permission,
                                  request->resource)) {
        return deny(gateway, ACTION_GATEWAY_DENIAL_SANDBOX);
    }

    const bool approval_required =
        request->permission == PERMISSION_EXECUTE ||
        request->permission == PERMISSION_SELF_MODIFY || request->approval_id != 0;
    if (approval_required) {
        const ApprovalRequest *approval =
            (request->approval_id && gateway->approvals)
                ? approval_get(gateway->approvals, request->approval_id, now)
                : NULL;
        if (!approval || approval->status != APPROVAL_GRANTED ||
            strcmp(approval->requester, request->requester) != 0 ||
            strcmp(approval->action, request->action) != 0 ||
            strcmp(approval->resource, request->resource) != 0) {
            return deny(gateway, ACTION_GATEWAY_DENIAL_APPROVAL);
        }
    }

    if (gateway->circuit && !circuit_breaker_allow(gateway->circuit, now)) {
        return deny(gateway, ACTION_GATEWAY_DENIAL_CIRCUIT_OPEN);
    }
    if (gateway->limiter &&
        (request->rate_cost <= 0.0 ||
         !rate_limiter_consume(gateway->limiter, request->rate_cost, now))) {
        return deny(gateway, ACTION_GATEWAY_DENIAL_RATE_LIMIT);
    }

    char scoped_key[IDEMPOTENCY_KEY];
    if (gateway->idempotency) {
        IdempotencyEntry entry;
        if (!request->fingerprint ||
            !scoped_idempotency_key(request, scoped_key, sizeof(scoped_key))) {
            return deny(gateway, ACTION_GATEWAY_DENIAL_IDEMPOTENCY_INVALID);
        }

        const IdempotencyDecision decision =
            request->require_durable_idempotency
                ? idempotency_begin_durable(gateway->idempotency, scoped_key,
                                            request->fingerprint)
                : idempotency_begin(gateway->idempotency, scoped_key,
                                    request->fingerprint);
        if (decision == IDEMPOTENCY_REPLAY) {
            if (!idempotency_get_copy(gateway->idempotency, scoped_key, &entry) ||
                entry.status != IDEMPOTENCY_SUCCEEDED ||
                strlen(entry.result) >= result_size) {
                return deny(gateway, ACTION_GATEWAY_DENIAL_REPLAY_UNAVAILABLE);
            }
            memcpy(result, entry.result, strlen(entry.result) + 1);
            gateway->replayed++;
            return true;
        }
        if (decision != IDEMPOTENCY_NEW) {
            return deny(gateway, ACTION_GATEWAY_DENIAL_IDEMPOTENCY_REJECTED);
        }
    }

    const uint32_t span =
        gateway->trace ? trace_span_start(gateway->trace, 0, request->action, now) : 0;
    const int status =
        execute(context, request->action, request->resource, result, result_size);
    result[result_size - 1] = '\0';

    if (gateway->trace && span) {
        trace_span_finish(gateway->trace, span, status == 0, *gateway->now_ms);
    }
    if (gateway->circuit) {
        if (status == 0) {
            circuit_breaker_success(gateway->circuit);
        } else {
            circuit_breaker_failure(gateway->circuit, *gateway->now_ms);
        }
    }
    if (gateway->idempotency &&
        !idempotency_finish(gateway->idempotency, scoped_key,
                             status == 0, status == 0 ? result : "")) {
        /* The action may already have run, but its terminal idempotency state
         * was not durably recorded. Fail closed and leave the claim pending. */
        return deny(gateway, ACTION_GATEWAY_DENIAL_IDEMPOTENCY_RECORD_FAILED);
    }

    if (status != 0) {
        return deny(gateway, ACTION_GATEWAY_DENIAL_EXECUTION_FAILED);
    }

    gateway->executed++;
    return true;
}
