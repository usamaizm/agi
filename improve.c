#include "improve.h"

#include <limits.h>
#include <math.h>
#include <string.h>
#include <time.h>

static ImproveState state = {0};

void improve_init(void* state_) {
    ImproveState* is = (ImproveState*)state_;
    if (!is) return;
    memset(is, 0, sizeof(*is));
}

void improve_run(void* state_) {
    /* Ticking decays no rate. */
    (void)state_;
}

void improve_cleanup(void* state_) {
    improve_init(state_);
}

void improve_practice(ImproveState* is) {
    if (!is || is->practice_count < 0 ||
        is->practice_count >= INT_MAX) {
        return;
    }
    is->practice_count++;
    is->last_improvement = (float)time(NULL);
}

float improve_get_skill(ImproveState* is) {
    return is ? is->skill_level : -1.0f;
}

float improve_get_rate(ImproveState* is) {
    return is ? is->improvement_rate : -1.0f;
}

int improve_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(ImproveReportMsg)) {
        return -1;
    }
    ImproveReportMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    if (!isfinite(payload.improvement_rate) ||
        payload.improvement_rate < 0.0f ||
        !isfinite(payload.skill_level) ||
        payload.skill_level < 0.0f ||
        payload.skill_level > 1.0f ||
        payload.practice_count < 0 ||
        !isfinite(payload.last_improvement) ||
        payload.last_improvement < 0.0f) {
        return -1;
    }
    state.improvement_rate = payload.improvement_rate;
    state.skill_level = payload.skill_level;
    state.practice_count = payload.practice_count;
    state.last_improvement = payload.last_improvement;
    return 0;
}

ImproveState* improve_module_state(void) {
    return &state;
}

Module* improve_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "improve", &state, improve_init,
                      improve_run, improve_cleanup);
    }
    return &m;
}
