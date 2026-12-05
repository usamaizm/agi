#include "running.h"

void running_init(void* state) {
    RunningState* r = (RunningState*)state;
    r->speed = 0.0f;
    r->pace = 0.0f;
    r->heart_rate_elevation = 0.0f;
    r->stride_length = 0.8f;
    r->endurance = 100.0f;
    r->is_running = 0;
}

void running_run(void* state) {
    RunningState* r = (RunningState*)state;
    if (!r->is_running) {
        r->speed = 0.0f;
        r->pace = 0.0f;
        r->heart_rate_elevation *= 0.95f;
        return;
    }
    r->endurance -= 0.1f;
    if (r->endurance < 0.0f) r->endurance = 0.0f;
    r->heart_rate_elevation += 0.5f;
    if (r->heart_rate_elevation > 100.0f) r->heart_rate_elevation = 100.0f;
    r->pace = r->speed * 0.2f;
    if (r->endurance <= 0.0f) {
        r->is_running = 0;
    }
}

void running_cleanup(void* state) {
    (void)state;
}

void running_start(RunningState* r) {
    if (!r) return;
    r->is_running = 1;
    r->speed = 3.0f;
    r->pace = 0.6f;
    r->heart_rate_elevation = 20.0f;
    r->stride_length = 1.2f;
}

void running_stop(RunningState* r) {
    if (!r) return;
    r->is_running = 0;
    r->speed = 0.0f;
    r->pace = 0.0f;
}

float running_get_pace(RunningState* r) {
    return r ? r->pace : 0.0f;
}

float running_get_endurance(RunningState* r) {
    return r ? r->endurance : 0.0f;
}

static RunningState state = {0};

RunningState* running_module_state(void) {
    return &state;
}

Module* running_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "running", &state, running_init, running_run, running_cleanup);
    }
    return &m;
}
