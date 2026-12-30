/*
 * router.c — the general routing core.
 *
 * First rule for a (source, target) pair decides, for any signal
 * type; the router is consulted on every send. One routing
 * mechanism for everything (see router.h). See docs/PROTOCOLS.md
 * for what actually flows today.
 */

#include "router.h"
#include <math.h>
#include <string.h>

static RouterState state = {0};

void router_init(void* state_ptr) {
    RouterState* r = (RouterState*)state_ptr;
    if (!r) return;
    memset(r, 0, sizeof(RouterState));
}

/* First rule for the (source, target) pair decides, any signal type.
 * Advisory rules never block. No rule = denied. */
static int rule_allows_pair(RouterState* r, const char* source, const char* target) {
    for (int i = 0; i < r->rule_count; i++) {
        RouterRule* rule = &r->rules[i];
        if (strcmp(rule->source, source) == 0 && strcmp(rule->target, target) == 0) {
            return rule->advisory_only || rule->allowed;
        }
    }
    return 0;
}

/* Highest-priority active signal whose rule allows it. Mirrors
 * attention_router_select's scan (first wins ties; priorities <= -1
 * never select). With consume=1 the chosen signal is deactivated. */
static int select_best(RouterState* r, int consume) {
    int best = -1;
    float best_priority = -1.0f;
    int skipped_blocked = 0;
    for (int i = 0; i < r->signal_count; i++) {
        RouterSignal* s = &r->signals[i];
        if (!s->active) continue;
        if (!rule_allows_pair(r, s->source, s->target)) {
            skipped_blocked = 1;
            continue;
        }
        if (s->priority > best_priority) {
            best = i;
            best_priority = s->priority;
        }
    }
    if (best < 0) return -1;
    strncpy(r->current_target, r->signals[best].target, sizeof(r->current_target) - 1);
    r->current_target[sizeof(r->current_target) - 1] = '\0';
    if (consume) {
        r->signals[best].active = 0;
        r->routed_count++;
        if (skipped_blocked) r->blocked_skips++;
    }
    return best;
}

void router_run(void* state_ptr) {
    RouterState* r = (RouterState*)state_ptr;
    if (!r) return;
    select_best(r, 1);   /* consume at most one pending signal per invocation */
}

void router_cleanup(void* state_ptr) {
    router_init(state_ptr);
}

static int valid_rule_args(RouterState* r, const char* source,
                           const char* target, const char* signal_type) {
    return r && source && target && signal_type &&
           source[0] && target[0] && signal_type[0] &&
           strlen(source) < sizeof(r->rules[0].source) &&
           strlen(target) < sizeof(r->rules[0].target) &&
           strlen(signal_type) < sizeof(r->rules[0].signal_type);
}

static void fill_rule(RouterRule* rule, const char* source,
                      const char* target, const char* signal_type,
                      int allowed, int advisory_only, int learned) {
    memset(rule, 0, sizeof(*rule));
    strncpy(rule->source, source, sizeof(rule->source) - 1);
    strncpy(rule->target, target, sizeof(rule->target) - 1);
    strncpy(rule->signal_type, signal_type, sizeof(rule->signal_type) - 1);
    rule->allowed = allowed ? 1 : 0;
    rule->advisory_only = advisory_only ? 1 : 0;
    rule->learned = learned ? 1 : 0;
    rule->refcount = learned ? 1 : 0;
}

int router_allow(RouterState* r, const char* source, const char* target, const char* signal_type, int allowed, int advisory_only) {
    if (!valid_rule_args(r, source, target, signal_type) ||
        r->rule_count >= ROUTER_MAX_RULES) return -1;
    /* Explicit policy inserts ahead of learned rules so it wins
     * first-match whenever it is installed. */
    int at = r->rule_count;
    while (at > 0 && r->rules[at - 1].learned) at--;
    memmove(&r->rules[at + 1], &r->rules[at],
            (size_t)(r->rule_count - at) * sizeof(RouterRule));
    fill_rule(&r->rules[at], source, target, signal_type,
              allowed, advisory_only, 0);
    r->rule_count++;
    return at;
}

int router_learn(RouterState* r, const char* source, const char* target, const char* signal_type) {
    if (!valid_rule_args(r, source, target, signal_type)) return -1;
    for (int i = 0; i < r->rule_count; i++) {
        RouterRule* rule = &r->rules[i];
        if (rule->learned && strcmp(rule->source, source) == 0 &&
            strcmp(rule->target, target) == 0 &&
            strcmp(rule->signal_type, signal_type) == 0) {
            rule->refcount++;
            return 0;
        }
    }
    if (r->rule_count >= ROUTER_MAX_RULES) return -1;
    fill_rule(&r->rules[r->rule_count++], source, target, signal_type,
              1, 0, 1);
    return 1;
}

int router_forget(RouterState* r, const char* source, const char* target, const char* signal_type) {
    if (!valid_rule_args(r, source, target, signal_type)) return -1;
    for (int i = 0; i < r->rule_count; i++) {
        RouterRule* rule = &r->rules[i];
        if (rule->learned && strcmp(rule->source, source) == 0 &&
            strcmp(rule->target, target) == 0 &&
            strcmp(rule->signal_type, signal_type) == 0) {
            if (--rule->refcount > 0) return 0;
            memmove(&r->rules[i], &r->rules[i + 1],
                    (size_t)(r->rule_count - i - 1) * sizeof(RouterRule));
            r->rule_count--;
            memset(&r->rules[r->rule_count], 0, sizeof(RouterRule));
            return 1;
        }
    }
    return -1;
}

int router_learned_count(RouterState* r) {
    if (!r) return -1;
    int count = 0;
    for (int i = 0; i < r->rule_count; i++) {
        if (r->rules[i].learned) count++;
    }
    return count;
}

int router_lookup(RouterState* r, const char* source, const char* target, const char* signal_type) {
    if (!r || !source || !target || !signal_type) return -1;
    for (int i = 0; i < r->rule_count; i++) {
        RouterRule* rule = &r->rules[i];
        if (strcmp(rule->source, source) == 0 && strcmp(rule->target, target) == 0 &&
            (strcmp(rule->signal_type, "*") == 0 ||
             strcmp(rule->signal_type, signal_type) == 0)) {
            return (rule->advisory_only || rule->allowed) ? 1 : 0;
        }
    }
    return -1;
}

int router_is_allowed(RouterState* r, const char* source, const char* target, const char* signal_type) {
    return router_lookup(r, source, target, signal_type) == 1;
}

int router_add_signal(RouterState* r, const char* source, const char* target, float priority) {
    if (!r || !source || !target || !source[0] || !target[0] ||
        strlen(source) >= sizeof(r->signals[0].source) ||
        strlen(target) >= sizeof(r->signals[0].target) ||
        !isfinite(priority) ||
        r->signal_count >= ROUTER_MAX_SIGNALS) return -1;
    RouterSignal* s = &r->signals[r->signal_count++];
    strncpy(s->source, source, sizeof(s->source) - 1);
    s->source[sizeof(s->source) - 1] = '\0';
    strncpy(s->target, target, sizeof(s->target) - 1);
    s->target[sizeof(s->target) - 1] = '\0';
    s->priority = priority;
    s->active = 1;
    return r->signal_count - 1;
}

const char* router_select(RouterState* r) {
    if (!r) return NULL;
    return select_best(r, 0) >= 0 ? r->current_target : NULL;
}

void router_clear(RouterState* r) {
    if (!r) return;
    r->signal_count = 0;
    r->current_target[0] = '\0';
}

int router_handle_message(const Message* msg) {
    if (msg && msg->type == MSG_REQUEST && msg->size == sizeof(RouterCmdMsg)) {
        RouterCmdMsg p; memcpy(&p, msg->data, sizeof(p));
        if (p.magic != ROUTER_CMD_MAGIC) return -1;
    if (p.op==ROUTER_CMD_ALLOW) {
        if (!memchr(p.source,0,sizeof p.source)||!memchr(p.target,0,sizeof p.target)||!memchr(p.signal_type,0,sizeof p.signal_type)||(p.allowed!=0&&p.allowed!=1)||(p.advisory_only!=0&&p.advisory_only!=1)) return -1;
        return router_allow(&state,p.source,p.target,p.signal_type,p.allowed,p.advisory_only)>=0?0:-1;
    }
    if (p.op==ROUTER_CMD_SIGNAL) {
        if (!memchr(p.source,0,sizeof p.source)||!memchr(p.target,0,sizeof p.target)||!isfinite(p.priority)) return -1;
        return router_add_signal(&state,p.source,p.target,p.priority)>=0?0:-1;
    }
    if (p.op==ROUTER_CMD_RUN) { long before=state.routed_count; router_run(&state); return state.routed_count>before?0:-1; }
    return -1;
    }
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(RouterReportMsg)) {
        return -1;
    }
    RouterReportMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    if (state.rule_count < 0 || state.rule_count > ROUTER_MAX_RULES ||
        state.signal_count < 0 ||
        state.signal_count > ROUTER_MAX_SIGNALS ||
        state.routed_count < 0 || state.blocked_skips < 0 ||
        !memchr(state.current_target, '\0',
                sizeof(state.current_target)) ||
        !memchr(payload.current_target, '\0',
                sizeof(payload.current_target))) {
        return -1;
    }
    size_t target_len = strlen(payload.current_target);
    for (size_t i = target_len; i < sizeof(payload.current_target); i++) {
        if (payload.current_target[i] != '\0') return -1;
    }
    int64_t active = 0;
    for (int i = 0; i < state.signal_count; i++) {
        if (state.signals[i].active) active++;
    }
    if (payload.rule_count != (int64_t)state.rule_count ||
        payload.signal_count != (int64_t)state.signal_count ||
        payload.active_signal_count != active ||
        payload.routed_count != (int64_t)state.routed_count ||
        payload.blocked_skips != (int64_t)state.blocked_skips ||
        strcmp(payload.current_target, state.current_target) != 0) {
        return -1;
    }
    return 0;
}

RouterState* router_module_state(void) {
    return &state;
}

Module* router_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "router", &state, router_init, router_run, router_cleanup);
    }
    return &m;
}
