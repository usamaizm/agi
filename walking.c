#include "walking.h"
#include <math.h>
#include <string.h>

void walking_init(void* state) {
    WalkingState* ws = (WalkingState*)state;
    ws->step_count = 0;
    ws->cadence = 0.0f;
    ws->balance = 1.0f;
    ws->gait_phase = 0.0f;
    ws->terrain_type = TERRAIN_FLAT;
}

void walking_run(void* state) {
    /* No fabricated drift: gait phase, balance, and cadence do
     * not move on a timer; they change only on producer reports. */
    (void)state;
}

void walking_cleanup(void* state) {
    (void)state;
}

void walking_step(WalkingState* ws) {
    /* Counts one producer-reported step. Cadence, gait phase, and
     * balance are not derived from the count; they are recorded
     * only from producer reports. */
    if (!ws) return;
    ws->step_count++;
}

float walking_get_cadence(WalkingState* ws) {
    return ws ? ws->cadence : 0.0f;
}

float walking_get_balance(WalkingState* ws) {
    return ws ? ws->balance : 0.0f;
}

static WalkingState state = {0};

WalkingState* walking_module_state(void) {
    return &state;
}

Module* walking_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "walking", &state, walking_init, walking_run, walking_cleanup);
    }
    return &m;
}

int walking_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(WalkingReportMsg)) {
        return -1;
    }
    WalkingReportMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    if (payload.step_count < 0 ||
        !isfinite(payload.cadence) || payload.cadence < 0.0f ||
        !isfinite(payload.balance) || payload.balance < 0.0f ||
        payload.balance > 1.0f ||
        !isfinite(payload.gait_phase) || payload.gait_phase < 0.0f ||
        payload.gait_phase > 1.0f ||
        payload.terrain_type < TERRAIN_FLAT ||
        payload.terrain_type > TERRAIN_STAIRS) {
        return -1;
    }
    state.step_count = payload.step_count;
    state.cadence = payload.cadence;
    state.balance = payload.balance;
    state.gait_phase = payload.gait_phase;
    state.terrain_type = payload.terrain_type;
    return 0;
}
