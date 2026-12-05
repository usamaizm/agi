#include "attention_router.h"
#include <string.h>

static AttentionRouterState state = {0};

void attention_router_init(void* state_ptr) {
    AttentionRouterState* ar = (AttentionRouterState*)state_ptr;
    if (!ar) return;
    memset(ar, 0, sizeof(AttentionRouterState));
}

void attention_router_run(void* state_ptr) {
    AttentionRouterState* ar = (AttentionRouterState*)state_ptr;
    if (ar) attention_router_select(ar);
}

void attention_router_cleanup(void* state_ptr) {
    (void)state_ptr;
}

int attention_router_add_signal(AttentionRouterState* ar, const char* source, const char* target, float priority) {
    if (!ar || !source || !target || ar->signal_count >= ATTENTION_ROUTER_MAX_SIGNALS) return -1;
    AttentionSignal* s = &ar->signals[ar->signal_count++];
    strncpy(s->source, source, sizeof(s->source) - 1);
    s->source[sizeof(s->source) - 1] = '\0';
    strncpy(s->target, target, sizeof(s->target) - 1);
    s->target[sizeof(s->target) - 1] = '\0';
    s->priority = priority;
    s->active = 1;
    return ar->signal_count - 1;
}

const char* attention_router_select(AttentionRouterState* ar) {
    if (!ar) return NULL;
    int best = -1;
    float best_priority = -1.0f;
    for (int i = 0; i < ar->signal_count; i++) {
        if (ar->signals[i].active && ar->signals[i].priority > best_priority) {
            best = i;
            best_priority = ar->signals[i].priority;
        }
    }
    if (best < 0) return NULL;
    strncpy(ar->current_target, ar->signals[best].target, sizeof(ar->current_target) - 1);
    ar->current_target[sizeof(ar->current_target) - 1] = '\0';
    return ar->current_target;
}

void attention_router_clear(AttentionRouterState* ar) {
    if (!ar) return;
    ar->signal_count = 0;
    ar->current_target[0] = '\0';
}

AttentionRouterState* attention_router_module_state(void) {
    return &state;
}

Module* attention_router_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "attention_router", &state, attention_router_init, attention_router_run, attention_router_cleanup);
    }
    return &m;
}
