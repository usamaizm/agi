#ifndef ATTENTION_ROUTER_H
#define ATTENTION_ROUTER_H

#include "module.h"

#define ATTENTION_ROUTER_MAX_SIGNALS 64

typedef struct {
    char source[32];
    char target[32];
    float priority;
    int active;
} AttentionSignal;

typedef struct {
    AttentionSignal signals[ATTENTION_ROUTER_MAX_SIGNALS];
    int signal_count;
    char current_target[32];
} AttentionRouterState;

void attention_router_init(void* state);
void attention_router_run(void* state);
void attention_router_cleanup(void* state);

int attention_router_add_signal(AttentionRouterState* ar, const char* source, const char* target, float priority);
const char* attention_router_select(AttentionRouterState* ar);
void attention_router_clear(AttentionRouterState* ar);

AttentionRouterState* attention_router_module_state(void);
Module* attention_router_module(void);

#endif
