#include "walking.h"

void walking_init(void* state) {
    WalkingState* ws = (WalkingState*)state;
    ws->step_count = 0;
    ws->cadence = 0.0f;
    ws->balance = 1.0f;
    ws->gait_phase = 0.0f;
    ws->terrain_type = TERRAIN_FLAT;
}

void walking_run(void* state) {
    WalkingState* ws = (WalkingState*)state;
    ws->gait_phase += 0.05f;
    if (ws->gait_phase > 1.0f) {
        ws->gait_phase -= 1.0f;
    }
    if (ws->cadence > 0.0f) {
        ws->balance += (0.95f - ws->balance) * 0.01f;
    }
    if (ws->terrain_type == TERRAIN_ROUGH) {
        ws->balance *= 0.995f;
    }
    if (ws->balance < 0.3f) {
        ws->cadence *= 0.9f;
    }
}

void walking_cleanup(void* state) {
    (void)state;
}

void walking_step(WalkingState* ws) {
    if (!ws) return;
    ws->step_count++;
    ws->cadence = 60.0f / (1.0f + (float)(ws->step_count % 10) * 0.1f);
    ws->gait_phase = 0.0f;
    float terrain_penalty = 1.0f;
    switch (ws->terrain_type) {
        case TERRAIN_UPHILL:   terrain_penalty = 0.85f; break;
        case TERRAIN_DOWNHILL: terrain_penalty = 1.1f;  break;
        case TERRAIN_ROUGH:    terrain_penalty = 0.7f;  break;
        case TERRAIN_STAIRS:   terrain_penalty = 0.6f;  break;
        default: break;
    }
    ws->balance *= terrain_penalty;
    if (ws->balance > 1.0f) ws->balance = 1.0f;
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
