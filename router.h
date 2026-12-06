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
 *   active signal whose rule allows it (non-consuming, like
 *   attention_router_select). router_run() consumes one such signal
 *   per call — bounded work per tick; reactor's loop drives it
 *   through the standard run_autonomous sweep.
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

#define ROUTER_MAX_RULES 256
#define ROUTER_MAX_SIGNALS 64

typedef struct {
    char source[64];
    char target[64];
    char signal_type[32];
    int allowed;
    int advisory_only;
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

int router_allow(RouterState* r, const char* source, const char* target, const char* signal_type, int allowed, int advisory_only);
/* Three-way verdict for the send path: 1 = a rule allows (advisory
 * rules always allow), 0 = a rule explicitly denies, -1 = no rule
 * (undeclared connection). A rule whose signal_type is "*" matches
 * any signal type. First matching rule decides. */
int router_lookup(RouterState* r, const char* source, const char* target, const char* signal_type);
int router_is_allowed(RouterState* r, const char* source, const char* target, const char* signal_type);
int router_add_signal(RouterState* r, const char* source, const char* target, float priority);
const char* router_select(RouterState* r);
void router_clear(RouterState* r);

RouterState* router_module_state(void);
Module* router_module(void);

#endif
