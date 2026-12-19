#include "running.h"
#include <math.h>
#include <string.h>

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
    /* No fabricated drift: endurance, heart-rate elevation, pace,
     * and speed do not move on a timer. */
    (void)state;
}

void running_cleanup(void* state) {
    (void)state;
}

void running_start(RunningState* r) {
    /* Marks running only; speed/pace/heart-rate/stride are
     * producer-reported, never invented here. */
    if (!r) return;
    r->is_running = 1;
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

int running_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(RunningReportMsg)) {
        return -1;
    }
    RunningReportMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    if (!isfinite(payload.speed) || payload.speed < 0.0f ||
        !isfinite(payload.pace) || payload.pace < 0.0f ||
        !isfinite(payload.heart_rate_elevation) ||
        payload.heart_rate_elevation < 0.0f ||
        !isfinite(payload.stride_length) ||
        payload.stride_length < 0.0f ||
        !isfinite(payload.endurance) || payload.endurance < 0.0f ||
        payload.endurance > 100.0f ||
        (payload.is_running != 0 && payload.is_running != 1) ||
        (payload.is_running == 0 &&
         (payload.speed != 0.0f || payload.pace != 0.0f))) {
        return -1;
    }
    state.speed = payload.speed;
    state.pace = payload.pace;
    state.heart_rate_elevation = payload.heart_rate_elevation;
    state.stride_length = payload.stride_length;
    state.endurance = payload.endurance;
    state.is_running = payload.is_running;
    return 0;
}
