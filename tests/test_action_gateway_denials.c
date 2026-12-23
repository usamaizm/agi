#include "action_gateway.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static int execute_ok(void *context, const char *action, const char *resource,
                      char *result, size_t result_size) {
    (void)context; (void)action; (void)resource;
    snprintf(result, result_size, "ok");
    return 0;
}

static int execute_fail(void *context, const char *action, const char *resource,
                        char *result, size_t result_size) {
    (void)context; (void)action; (void)resource;
    snprintf(result, result_size, "failed");
    return 1;
}

typedef struct {
    PermissionManager permissions;
    SandboxPolicy sandbox;
    uint64_t now_ms;
    ActionGateway gateway;
    ActionGatewayRequest request;
    char result[ACTION_GATEWAY_RESULT];
} Fixture;

static void fixture_init(Fixture *f) {
    memset(f, 0, sizeof(*f));
    permission_manager_init(&f->permissions);
    assert(permission_manager_set(&f->permissions, PERMISSION_WRITE,
                                  "file", true) == 0);
    assert(permission_manager_set(&f->permissions, PERMISSION_EXECUTE,
                                  "file", true) == 1);
    sandbox_policy_init(&f->sandbox, &f->permissions);
    f->now_ms = 100;
    action_gateway_init(&f->gateway, &f->permissions, &f->sandbox, NULL, NULL,
                        NULL, NULL, NULL, &f->now_ms);
    f->request = (ActionGatewayRequest){
        .permission = PERMISSION_WRITE, .requester = "test",
        .action = "write", .resource = "file", .rate_cost = 1.0};
}

static void assert_ledger_invariant(const ActionGateway *gateway) {
    uint64_t sum = 0;
    for (int r = ACTION_GATEWAY_DENIAL_NONE + 1;
         r < ACTION_GATEWAY_DENIAL_REASON_COUNT; ++r) {
        sum += action_gateway_denial_count(gateway,
                                           (ActionGatewayDenialReason)r);
    }
    /* Exactly one recorded reason per counted denial. */
    assert(sum == gateway->denied);
}

static void expect_denial(Fixture *f, ActionGatewayExecuteFn execute,
                          ActionGatewayDenialReason reason) {
    const uint64_t before = f->gateway.denied;
    const uint64_t reason_before =
        action_gateway_denial_count(&f->gateway, reason);
    assert(!action_gateway_execute(&f->gateway, &f->request, execute, NULL,
                                   f->result, sizeof(f->result)));
    assert(f->gateway.denied == before + 1);
    assert(action_gateway_denial_count(&f->gateway, reason) ==
           reason_before + 1);
    assert(action_gateway_last_denial_reason(&f->gateway) == reason);
    assert_ledger_invariant(&f->gateway);
}

int main(void) {
    Fixture f;

    /* Query API is total: NULL / out-of-range never crash or invent counts. */
    assert(action_gateway_denial_count(NULL, ACTION_GATEWAY_DENIAL_PERMISSION) == 0);
    assert(action_gateway_last_denial_reason(NULL) == ACTION_GATEWAY_DENIAL_NONE);
    assert(strcmp(action_gateway_denial_reason_name(
                      ACTION_GATEWAY_DENIAL_REASON_COUNT), "unknown") == 0);
    for (int r = 0; r < ACTION_GATEWAY_DENIAL_REASON_COUNT; ++r) {
        const char *name =
            action_gateway_denial_reason_name((ActionGatewayDenialReason)r);
        assert(name && name[0]);
    }

    /* Success records no denial. */
    fixture_init(&f);
    assert(action_gateway_last_denial_reason(&f.gateway) ==
           ACTION_GATEWAY_DENIAL_NONE);
    assert(action_gateway_execute(&f.gateway, &f.request, execute_ok, NULL,
                                  f.result, sizeof(f.result)));
    assert(f.gateway.denied == 0 && f.gateway.executed == 1);
    assert_ledger_invariant(&f.gateway);

    /* Invalid request. */
    fixture_init(&f);
    f.request.requester = NULL;
    expect_denial(&f, execute_ok, ACTION_GATEWAY_DENIAL_INVALID_REQUEST);

    /* Permission gate (no rule for this resource). */
    fixture_init(&f);
    f.request.resource = "other";
    expect_denial(&f, execute_ok, ACTION_GATEWAY_DENIAL_PERMISSION);

    /* Sandbox gate (permission passes, sandbox disabled). */
    fixture_init(&f);
    f.sandbox.enabled = false;
    expect_denial(&f, execute_ok, ACTION_GATEWAY_DENIAL_SANDBOX);

    /* Approval gate (EXECUTE without a granted approval). */
    fixture_init(&f);
    f.request.permission = PERMISSION_EXECUTE;
    f.request.action = "execute";
    expect_denial(&f, execute_ok, ACTION_GATEWAY_DENIAL_APPROVAL);

    /* Circuit gate. */
    fixture_init(&f);
    CircuitBreaker circuit;
    assert(circuit_breaker_init(&circuit, 1, 1000));
    circuit_breaker_failure(&circuit, f.now_ms);
    f.gateway.circuit = &circuit;
    expect_denial(&f, execute_ok, ACTION_GATEWAY_DENIAL_CIRCUIT_OPEN);

    /* Rate gate (non-positive cost, limiter untouched). */
    fixture_init(&f);
    RateLimiter limiter;
    assert(rate_limiter_init(&limiter, 2.0, 1.0, f.now_ms));
    f.gateway.limiter = &limiter;
    f.request.rate_cost = -1.0;
    expect_denial(&f, execute_ok, ACTION_GATEWAY_DENIAL_RATE_LIMIT);
    assert(rate_limiter_available(&limiter) == 2.0);

    /* Idempotency: missing fingerprint, then conflicting fingerprint. */
    fixture_init(&f);
    IdempotencyStore store;
    idempotency_store_init(&store);
    f.gateway.idempotency = &store;
    f.request.idempotency_key = "k1";
    expect_denial(&f, execute_ok, ACTION_GATEWAY_DENIAL_IDEMPOTENCY_INVALID);
    f.request.fingerprint = "fp1";
    assert(action_gateway_execute(&f.gateway, &f.request, execute_ok, NULL,
                                  f.result, sizeof(f.result)));
    /* Replay records no denial. */
    assert(action_gateway_execute(&f.gateway, &f.request, execute_ok, NULL,
                                  f.result, sizeof(f.result)));
    assert(f.gateway.replayed == 1);
    assert_ledger_invariant(&f.gateway);
    f.request.fingerprint = "different";
    expect_denial(&f, execute_ok, ACTION_GATEWAY_DENIAL_IDEMPOTENCY_REJECTED);

    /* Execution failure is one denial with its own reason. */
    fixture_init(&f);
    expect_denial(&f, execute_fail, ACTION_GATEWAY_DENIAL_EXECUTION_FAILED);
    assert(f.gateway.executed == 0);

    /* First refusing gate wins: permission + sandbox both refuse, only
     * permission is recorded. */
    fixture_init(&f);
    f.request.resource = "other";
    f.sandbox.enabled = false;
    expect_denial(&f, execute_ok, ACTION_GATEWAY_DENIAL_PERMISSION);
    assert(action_gateway_denial_count(&f.gateway,
                                       ACTION_GATEWAY_DENIAL_SANDBOX) == 0);

    /* Pre-gateway allowlist refusal records through the same ledger. */
    fixture_init(&f);
    assert(action_gateway_record_denial(&f.gateway,
                                        ACTION_GATEWAY_DENIAL_ALLOWLIST));
    assert(f.gateway.denied == 1);
    assert(action_gateway_denial_count(&f.gateway,
                                       ACTION_GATEWAY_DENIAL_ALLOWLIST) == 1);
    assert(action_gateway_last_denial_reason(&f.gateway) ==
           ACTION_GATEWAY_DENIAL_ALLOWLIST);
    assert(strcmp(action_gateway_denial_reason_name(
                      ACTION_GATEWAY_DENIAL_ALLOWLIST), "allowlist") == 0);
    /* Invalid recordings record nothing. */
    assert(!action_gateway_record_denial(NULL,
                                         ACTION_GATEWAY_DENIAL_ALLOWLIST));
    assert(!action_gateway_record_denial(&f.gateway,
                                         ACTION_GATEWAY_DENIAL_NONE));
    assert(!action_gateway_record_denial(
        &f.gateway, ACTION_GATEWAY_DENIAL_REASON_COUNT));
    assert(f.gateway.denied == 1);

    puts("test_action_gateway_denials: OK");
    return 0;
}
