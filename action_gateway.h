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
/* Exactly one reason is recorded for every denial counted in `denied`:
 * the first gate (in execute order) that refuses. Successes and replays
 * record nothing. Reasons are gate-level, not sub-causes. */
typedef enum {
    ACTION_GATEWAY_DENIAL_NONE = 0,
    ACTION_GATEWAY_DENIAL_INVALID_REQUEST,
    ACTION_GATEWAY_DENIAL_PERMISSION,
    ACTION_GATEWAY_DENIAL_SANDBOX,
    ACTION_GATEWAY_DENIAL_APPROVAL,
    ACTION_GATEWAY_DENIAL_CIRCUIT_OPEN,
    ACTION_GATEWAY_DENIAL_RATE_LIMIT,
    ACTION_GATEWAY_DENIAL_IDEMPOTENCY_INVALID,
    ACTION_GATEWAY_DENIAL_IDEMPOTENCY_REJECTED,
    ACTION_GATEWAY_DENIAL_REPLAY_UNAVAILABLE,
    ACTION_GATEWAY_DENIAL_IDEMPOTENCY_RECORD_FAILED,
    ACTION_GATEWAY_DENIAL_EXECUTION_FAILED,
    /* Pre-gateway exact-pair allowlist refusal (cognition agency):
     * recorded via action_gateway_record_denial so the ledger
     * invariant sum(reasons) == denied holds for every caller. */
    ACTION_GATEWAY_DENIAL_ALLOWLIST,
    ACTION_GATEWAY_DENIAL_REASON_COUNT
} ActionGatewayDenialReason;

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
    uint64_t denial_reasons[ACTION_GATEWAY_DENIAL_REASON_COUNT];
    ActionGatewayDenialReason last_denial_reason;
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

/* Ledger queries: count is 0 for NULL gateway or out-of-range reason;
 * last reason is NONE before any denial or for NULL gateway. */
uint64_t action_gateway_denial_count(const ActionGateway *gateway,
                                     ActionGatewayDenialReason reason);
ActionGatewayDenialReason action_gateway_last_denial_reason(
    const ActionGateway *gateway);
const char *action_gateway_denial_reason_name(ActionGatewayDenialReason reason);
/* Record a denial refused before action_gateway_execute (e.g. the
 * cognition exact-pair allowlist) in the same ledger: increments
 * denied, the reason counter, and last_denial_reason together.
 * Returns false and records nothing for NULL gateway or a
 * NONE/out-of-range reason. Saturating at UINT64_MAX. */
bool action_gateway_record_denial(ActionGateway *gateway,
                                  ActionGatewayDenialReason reason);

bool action_gateway_execute(
    ActionGateway *gateway,
    const ActionGatewayRequest *request,
    ActionGatewayExecuteFn execute,
    void *context,
    char *result,
    size_t result_size);
#endif
