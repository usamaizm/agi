#include "alertness.h"
#include <string.h>
#include <time.h>

static AlertnessState state = {0};

void alertness_init(void* st) {
    AlertnessState* a = (AlertnessState*)st;
    memset(a, 0, sizeof(AlertnessState));
    a->current_level = 0.7f;
    a->baseline = 0.7f;
    a->fatigue = 0.0f;
    a->last_update = time(NULL);
    a->sustained_cycles = 0;
}

void alertness_run(void* st) {
    AlertnessState* a = (AlertnessState*)st;
    a->sustained_cycles++;
    a->fatigue += 0.002f;
    if (a->fatigue > 1.0f) a->fatigue = 1.0f;
    a->current_level = a->baseline * (1.0f - a->fatigue * 0.5f);
    if (a->current_level < ALERTNESS_MIN) a->current_level = ALERTNESS_MIN;
    if (a->history_count < MAX_ALERTNESS_HISTORY) {
        a->history[a->history_count].level = a->current_level;
        a->history[a->history_count].sustained_focus = a->sustained_cycles > 50 ? 1.0f : (float)a->sustained_cycles / 50.0f;
        a->history[a->history_count].distractibility = a->fatigue;
        a->history[a->history_count].vigilance = a->current_level > 0.5f ? 1.0f : a->current_level * 2.0f;
        a->history[a->history_count].timestamp = time(NULL);
        a->history_count++;
    }
    a->last_update = time(NULL);
}

void alertness_cleanup(void* st) {
    (void)st;
}

void alertness_stimulate(AlertnessState* a, float amount) {
    if (!a) return;
    a->current_level += amount;
    if (a->current_level > ALERTNESS_MAX) a->current_level = ALERTNESS_MAX;
    a->fatigue *= 0.9f;
    a->sustained_cycles = 0;
}

void alertness_rest(AlertnessState* a) {
    if (!a) return;
    a->fatigue = 0.0f;
    a->current_level = a->baseline;
    a->sustained_cycles = 0;
}

float alertness_get_level(AlertnessState* a) {
    return a ? a->current_level : 0.0f;
}

float alertness_get_focus(AlertnessState* a) {
    if (!a) return 0.0f;
    float focus = a->current_level * (1.0f - a->fatigue * 0.7f);
    return focus < 0.0f ? 0.0f : focus;
}

int alertness_is_alert(AlertnessState* a) {
    return a && a->current_level > 0.4f;
}

AlertnessState* alertness_module_state(void) {
    return &state;
}

Module* alertness_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "alertness", &state, alertness_init, alertness_run, alertness_cleanup);
    }
    return &m;
}
