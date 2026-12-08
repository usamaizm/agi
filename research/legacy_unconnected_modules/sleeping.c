#include "sleeping.h"

void sleeping_init(void* state) {
    SleepingState* ss = (SleepingState*)state;
    ss->stage = STAGE_WAKING;
    ss->rem_cycles = 0;
    ss->brain_waves = 8.0f;
    ss->delta_activity = 0.0f;
}

void sleeping_run(void* state) {
    SleepingState* ss = (SleepingState*)state;
    switch (ss->stage) {
        case STAGE_WAKING:
            ss->brain_waves = 8.0f + (ss->brain_waves - 8.0f) * 0.9f;
            ss->delta_activity = 0.0f;
            break;
        case STAGE_N1:
            ss->brain_waves = 4.0f + (ss->brain_waves - 4.0f) * 0.9f;
            ss->delta_activity += 0.02f;
            break;
        case STAGE_N2:
            ss->brain_waves = 2.0f + (ss->brain_waves - 2.0f) * 0.9f;
            ss->delta_activity += 0.05f;
            break;
        case STAGE_N3:
            ss->brain_waves = 1.0f + (ss->brain_waves - 1.0f) * 0.9f;
            ss->delta_activity += 0.1f;
            break;
        case STAGE_REM:
            ss->brain_waves = 6.0f + (ss->brain_waves - 6.0f) * 0.9f;
            ss->delta_activity *= 0.95f;
            break;
    }
    if (ss->delta_activity > 1.0f) ss->delta_activity = 1.0f;
}

void sleeping_cleanup(void* state) {
    (void)state;
}

void sleeping_process_stage(SleepingState* ss) {
    if (!ss) return;
    ss->stage = (ss->stage + 1) % 5;
    if (ss->stage == STAGE_REM) {
        ss->rem_cycles++;
        ss->brain_waves = 6.0f;
    } else if (ss->stage == STAGE_N3) {
        ss->delta_activity = 0.5f;
    }
}

int sleeping_get_stage(SleepingState* ss) {
    return ss ? ss->stage : 0;
}

int sleeping_get_rem_count(SleepingState* ss) {
    return ss ? ss->rem_cycles : 0;
}

static SleepingState state = {0};

SleepingState* sleeping_module_state(void) {
    return &state;
}

Module* sleeping_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "sleeping", &state, sleeping_init, sleeping_run, sleeping_cleanup);
    }
    return &m;
}
