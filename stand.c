#include "stand.h"
#include <math.h>
#include <string.h>

void stand_init(void* state) {
    StandState* s = (StandState*)state;
    s->stability = 1.0f;
    s->posture_quality = 0.9f;
    s->energy_cost = 0.0f;
    s->stand_duration = 0.0f;
}

void stand_run(void* state) {
    /* No fabricated drift: duration, energy cost, stability, and
     * posture do not move on a timer. */
    (void)state;
}

void stand_cleanup(void* state) {
    (void)state;
}

void stand_maintain(StandState* s) {
    /* Explicitly restarts the reported stand interval only;
     * stability and posture are not improved by declaration. */
    if (!s) return;
    s->stand_duration = 0.0f;
}

float stand_get_stability(StandState* s) {
    return s ? s->stability : 0.0f;
}

void stand_shift_weight(StandState* s) {
    /* A weight shift with no producer report changes no recorded
     * state; stability/posture come from StandReportMsg. */
    (void)s;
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

int stand_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(StandReportMsg)) {
        return -1;
    }
    StandReportMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    if (!isfinite(payload.stability) || payload.stability < 0.0f ||
        payload.stability > 1.0f ||
        !isfinite(payload.posture_quality) ||
        payload.posture_quality < 0.0f ||
        payload.posture_quality > 1.0f ||
        !isfinite(payload.energy_cost) || payload.energy_cost < 0.0f ||
        !isfinite(payload.stand_duration) ||
        payload.stand_duration < 0.0f) {
        return -1;
    }
    stand_state.stability = payload.stability;
    stand_state.posture_quality = payload.posture_quality;
    stand_state.energy_cost = payload.energy_cost;
    stand_state.stand_duration = payload.stand_duration;
    return 0;
}
