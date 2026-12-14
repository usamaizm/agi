#ifndef ACTION_GATEWAY_H
#define ACTION_GATEWAY_H
#include "approval_manager.h"
#include "circuit_breaker.h"
#include "idempotency_store.h"
#include "permission_manager.h"
#include "rate_limiter.h"
#include "sandbox.h"
#include "trace_context.h"
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#define ACTION_GATEWAY_TEXT 96
#define ACTION_GATEWAY_RESULT 128
typedef int (*ActionGatewayExecuteFn)(void *context,
                                      const char *action,
                                      const char *resource,
                                      char *result,
                                      size_t result_size);
/* Every configured gate must pass; absent or invalid policy state denies execution. */
typedef struct {
    PermissionManager *permissions;
    SandboxPolicy *sandbox;
    ApprovalManager *approvals;
    CircuitBreaker *circuit;
    RateLimiter *limiter;
    IdempotencyStore *idempotency;
    TraceContext *trace;
    uint64_t *now_ms;
    uint64_t denied;
    uint64_t executed;
    uint64_t replayed;
} ActionGateway;

typedef struct {
    PermissionAction permission;
    const char *requester;
    const char *action;
    const char *resource;
    const char *idempotency_key;
    const char *fingerprint;
    bool require_durable_idempotency;
    uint32_t approval_id;
    double rate_cost;
} ActionGatewayRequest;

void action_gateway_init(
    ActionGateway *gateway,
    PermissionManager *permissions,
    SandboxPolicy *sandbox,
    ApprovalManager *approvals,
    CircuitBreaker *circuit,
    RateLimiter *limiter,
    IdempotencyStore *idempotency,
    TraceContext *trace,
    uint64_t *now_ms);

bool action_gateway_execute(
    ActionGateway *gateway,
    const ActionGatewayRequest *request,
    ActionGatewayExecuteFn execute,
    void *context,
    char *result,
    size_t result_size);
#endif