#ifndef ROUTER_H
#define ROUTER_H

/*
 * router.h — the general routing core.
 *
 * One routing mechanism for everything (Usama, 2026-12-05): rules
 * that say which source may signal which target (absorbed from
 * routing_table) plus priority selection over pending signals
 * (absorbed from attention_router). Router is the successor to both
 * modules; they remain in the tree until the checkup batch deletes
 * them on the maintainer's go-ahead.
 *
 * Semantics:
 * - Rules are first-match on (source, target, signal_type), like
 *   routing_table. No matching rule = denied (routing_table's
 *   default). An advisory_only rule never blocks: it records intent
 *   without enforcing it (routing_table stored the flag but never
 *   read it; router gives it its meaning).
 * - Signals are pending (source, target, priority) requests.
 *   router_select() returns the target of the highest-priority
 *   active signal whose pair rule allows it (non-consuming).
 *   router_run() consumes one such signal per call; its caller controls
 *   invocation frequency.
 *   when the caller invokes router_run(). There is no timer or tick
 *   requirement; the caller determines when another selection is made.
 * - Blocked signals stay pending: rules can change. Selection skips
 *   them and picks the highest-priority allowed signal instead.
 *
 * Router decides; it does not transport. Delivery is
 * kernel_send()/port_send() at the call site once router has
 * selected a target. The rule type is RouterRule (not RoutingRule)
 * so this header can coexist with routing_table.h until that module
 * is deleted.
 */

#include "module.h"
#include "port.h"
#include <stdint.h>

#define ROUTER_MAX_RULES 256
#define ROUTER_MAX_SIGNALS 64

typedef struct {
    char source[64];
    char target[64];
    char signal_type[32];
    int allowed;
    int advisory_only;
    int learned;  /* 1 = learned from a node descriptor, not explicit policy */
    int refcount; /* learned rules only: declarations backing this route */
} RouterRule;

typedef struct {
    char source[32];
    char target[32];
    float priority;
    int active;
} RouterSignal;

typedef struct {
    RouterRule rules[ROUTER_MAX_RULES];
    int rule_count;
    RouterSignal signals[ROUTER_MAX_SIGNALS];
    int signal_count;
    char current_target[32];
    long routed_count;     /* signals consumed by router_run */
    long blocked_skips;    /* routings that passed over a blocked signal */
} RouterState;

void router_init(void* state);
void router_run(void* state);
void router_cleanup(void* state);

/* Append a route rule; returns its zero-based index or -1 on invalid input/full table. */
int router_allow(RouterState* r, const char* source, const char* target, const char* signal_type, int allowed, int advisory_only);
/* Query a typed route: 1 = allowed (including advisory), 0 = denied,
 * -1 = no matching rule or invalid arguments. A signal_type of "*"
 * matches any type. The first matching rule decides. */
int router_lookup(RouterState* r, const char* source, const char* target, const char* signal_type);
/* Route learning: record a route declared by a joining node's
 * descriptor (producer -> receiver for a shared message ID).
 * Learned rules are refcounted (one count per declaring ID pair)
 * and always sit after explicit rules, so explicit policy — allow
 * or deny, whenever installed — wins first-match over anything
 * learned. Returns 1 when a new rule was created, 0 when an
 * existing learned rule's refcount rose, -1 on invalid/full. */
int router_learn(RouterState* r, const char* source, const char* target, const char* signal_type);
/* Retire one declaration of a learned route; the rule is removed
 * when its refcount reaches zero. Returns 1 when removed, 0 when
 * the refcount merely fell, -1 when no such learned rule exists.
 * Explicit rules are never touched. */
int router_forget(RouterState* r, const char* source, const char* target, const char* signal_type);
/* Number of learned rules currently in the table. */
int router_learned_count(RouterState* r);
/* Boolean convenience wrapper around router_lookup(); no-match is false. */
int router_is_allowed(RouterState* r, const char* source, const char* target, const char* signal_type);
/* Append a pending source/target signal; returns its index or -1 on failure. */
int router_add_signal(RouterState* r, const char* source, const char* target, float priority);
/* Return the selected target without consuming its pending signal, or NULL. */
const char* router_select(RouterState* r);
/* Discard all pending signals and clear current_target; rules are retained. */
void router_clear(RouterState* r);

/* Binary MSG_NOTIFY payload: a totals-only assertion
 * against the live routing table. Every field, including
 * current_target (zero-padded), must match current state
 * exactly; a report claiming different routing totals
 * rejects untouched. No rule or signal is ever accepted
 * by message: allowing, signalling, selecting, and
 * clearing stay the explicit router_* paths. */
typedef struct {
    int64_t rule_count;
    int64_t signal_count;
    int64_t active_signal_count;
    int64_t routed_count;
    int64_t blocked_skips;
    char current_target[32];
} RouterReportMsg;

/* Real handler (dummy-handler tranche 43): MSG_NOTIFY
 * RouterReportMsg validates the producer-reported
 * totals. Unknown types and malformed payloads reject
 * (-1) with state untouched. */
#define ROUTER_CMD_MAGIC 0x52545231u
typedef enum { ROUTER_CMD_ALLOW=1, ROUTER_CMD_SIGNAL=2, ROUTER_CMD_RUN=3 } RouterCmdOp;
typedef struct { uint32_t magic; int32_t op; char source[32]; char target[32]; char signal_type[32]; float priority; int32_t allowed; int32_t advisory_only; } RouterCmdMsg;
/* MSG_REQUEST command payload (handler tranche 1): typed, magic-checked,
 * fail-closed; invokes the real API, state untouched on reject.
 * MSG_NOTIFY report-sync above is retained as consistency check. */
int router_handle_message(const Message* msg);

RouterState* router_module_state(void);
Module* router_module(void);

#endif
