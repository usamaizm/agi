#include "action_gateway.h"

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

static bool deny(ActionGateway *gateway) {
    if (gateway) {
        gateway->denied++;
    }
    return false;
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
        return deny(gateway);
    }

    result[0] = '\0';
    const uint64_t now = *gateway->now_ms;

    if (!gateway->permissions ||
        !permission_manager_check(gateway->permissions, request->permission,
                                  request->resource)) {
        return deny(gateway);
    }
    if (!gateway->sandbox ||
        !sandbox_policy_authorize(gateway->sandbox, request->permission,
                                  request->resource)) {
        return deny(gateway);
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
            return deny(gateway);
        }
    }

    if (gateway->circuit && !circuit_breaker_allow(gateway->circuit, now)) {
        return deny(gateway);
    }
    if (gateway->limiter &&
        (request->rate_cost <= 0.0 ||
         !rate_limiter_consume(gateway->limiter, request->rate_cost, now))) {
        return deny(gateway);
    }

    if (gateway->idempotency) {
        if (!request->idempotency_key || !request->fingerprint) {
            return deny(gateway);
        }

        const IdempotencyDecision decision =
            idempotency_begin(gateway->idempotency, request->idempotency_key,
                              request->fingerprint);
        if (decision == IDEMPOTENCY_REPLAY) {
            const IdempotencyEntry *entry =
                idempotency_get(gateway->idempotency, request->idempotency_key);
            if (!entry || entry->status != IDEMPOTENCY_SUCCEEDED ||
                strlen(entry->result) >= result_size) {
                return deny(gateway);
            }
            memcpy(result, entry->result, strlen(entry->result) + 1);
            gateway->replayed++;
            return true;
        }
        if (decision != IDEMPOTENCY_NEW) {
            return deny(gateway);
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
    if (gateway->idempotency) {
        idempotency_finish(gateway->idempotency, request->idempotency_key,
                           status == 0, status == 0 ? result : "");
    }

    if (status != 0) {
        return deny(gateway);
    }

    gateway->executed++;
    return true;
}
