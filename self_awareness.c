#include "self_awareness.h"
#include <string.h>
#include <time.h>

static SelfAwarenessState state = {0};

void self_awareness_init(void* st) {
    SelfAwarenessState* s = (SelfAwarenessState*)st;
    memset(s, 0, sizeof(SelfAwarenessState));
    s->self_awareness_level = 0.3f;
    s->current_mode = META_AWARE;
    s->can_reflect = 1;
    s->last_self_check = time(NULL);
    s->introspection_depth = 0.2f;
}

void self_awareness_run(void* st) {
    SelfAwarenessState* s = (SelfAwarenessState*)st;
    if (time(NULL) - s->last_self_check > 8) {
        self_awareness_check(s);
        s->last_self_check = time(NULL);
    }
    s->self_awareness_level += 0.005f;
    if (s->self_awareness_level > 1.0f) s->self_awareness_level = 1.0f;
}

void self_awareness_cleanup(void* st) {
    (void)st;
}

void self_awareness_check(SelfAwarenessState* s) {
    if (!s) return;
    s->current_mode = META_MONITORING;
    if (s->history_count < MAX_METACOGNITIVE_STATES) {
        strncpy(s->history[s->history_count].description, "self check", MAX_STATE_DESC_LEN - 1);
        s->history[s->history_count].description[MAX_STATE_DESC_LEN - 1] = '\0';
        s->history[s->history_count].mode = META_MONITORING;
        s->history[s->history_count].clarity = s->self_awareness_level;
        s->history[s->history_count].timestamp = time(NULL);
        s->history_count++;
    }
}

void self_awareness_reflect(SelfAwarenessState* s, const char* state_desc) {
    if (!s || !state_desc) return;
    s->current_mode = META_REFLECTING;
    s->introspection_depth += 0.05f;
    if (s->introspection_depth > 1.0f) s->introspection_depth = 1.0f;
    if (s->history_count < MAX_METACOGNITIVE_STATES) {
        strncpy(s->history[s->history_count].description, state_desc, MAX_STATE_DESC_LEN - 1);
        s->history[s->history_count].description[MAX_STATE_DESC_LEN - 1] = '\0';
        s->history[s->history_count].mode = META_REFLECTING;
        s->history[s->history_count].clarity = s->self_awareness_level;
        s->history[s->history_count].timestamp = time(NULL);
        s->history_count++;
    }
}

float self_awareness_get_level(SelfAwarenessState* s) {
    return s ? s->self_awareness_level : 0.0f;
}

int self_awareness_is_aware(SelfAwarenessState* s) {
    return s ? s->current_mode >= META_AWARE : 0;
}

SelfAwarenessState* self_awareness_module_state(void) {
    return &state;
}

Module* self_awareness_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "self_awareness", &state, self_awareness_init, self_awareness_run, self_awareness_cleanup);
    }
    return &m;
}
