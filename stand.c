#include "stand.h"

void stand_init(void* state) {
    StandState* s = (StandState*)state;
    s->stability = 1.0f;
    s->posture_quality = 0.9f;
    s->energy_cost = 0.0f;
    s->stand_duration = 0.0f;
}

void stand_run(void* state) {
    StandState* s = (StandState*)state;
    s->stand_duration += 0.1f;
    s->energy_cost += 0.02f;
    if (s->stand_duration > 30.0f) {
        s->stability *= 0.998f;
        s->posture_quality *= 0.999f;
    }
    if (s->stability < 0.5f) {
        s->posture_quality *= 0.99f;
    }
}

void stand_cleanup(void* state) {
    (void)state;
}

void stand_maintain(StandState* s) {
    if (!s) return;
    s->stability += 0.05f;
    if (s->stability > 1.0f) s->stability = 1.0f;
    s->posture_quality += 0.03f;
    if (s->posture_quality > 1.0f) s->posture_quality = 1.0f;
    s->stand_duration = 0.0f;
}

float stand_get_stability(StandState* s) {
    return s ? s->stability : 0.0f;
}

void stand_shift_weight(StandState* s) {
    if (!s) return;
    s->stability *= 0.85f;
    s->posture_quality *= 0.9f;
    if (s->stability > 1.0f) s->stability = 1.0f;
}

static StandState stand_state = {0};

StandState* stand_module_state(void) {
    return &stand_state;
}

Module* stand_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "stand", &stand_state, stand_init, stand_run, stand_cleanup);
    }
    return &m;
}
