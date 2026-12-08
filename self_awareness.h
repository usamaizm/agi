#ifndef SELF_AWARENESS_H
#define SELF_AWARENESS_H

#include "module.h"
#include <time.h>

#define MAX_METACOGNITIVE_STATES 16
#define MAX_STATE_DESC_LEN 64

typedef enum {
    META_UNAWARE = 0,
    META_AWARE = 1,
    META_REFLECTING = 2,
    META_MONITORING = 3
} MetacognitiveMode;

typedef struct {
    char description[MAX_STATE_DESC_LEN];
    MetacognitiveMode mode;
    float clarity;
    time_t timestamp;
} MetacognitiveState;

typedef struct {
    MetacognitiveState history[MAX_METACOGNITIVE_STATES];
    int history_count;
    float self_awareness_level;
    MetacognitiveMode current_mode;
    int can_reflect;
    time_t last_self_check;
    float introspection_depth;
} SelfAwarenessState;

void self_awareness_init(void* state);
void self_awareness_run(void* state);
void self_awareness_cleanup(void* state);

void self_awareness_check(SelfAwarenessState* s);
void self_awareness_reflect(SelfAwarenessState* s, const char* state_desc);
float self_awareness_get_level(SelfAwarenessState* s);
int self_awareness_is_aware(SelfAwarenessState* s);

SelfAwarenessState* self_awareness_module_state(void);
Module* self_awareness_module(void);

#endif
