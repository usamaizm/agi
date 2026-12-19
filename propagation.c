#include "propagation.h"

#include <math.h>
#include <string.h>

static PropagationState propagation_state = {0};

static int propagation_unit(float value) {
    return isfinite(value) && value >= 0.0f && value <= 1.0f;
}

void propagation_init(void* state_) {
    PropagationState* p = (PropagationState*)state_;
    if (!p) return;
    memset(p, 0, sizeof(*p));
}

void propagation_run(void* state_) {
    /* Ticking propagates, decays, and reads nothing. */
    (void)state_;
}

void propagation_cleanup(void* state_) {
    propagation_init(state_);
}

void propagation_signal(PropagationState* p, float strength) {
    if (!p || !propagation_unit(strength)) return;
    p->signal_strength = strength;
    p->layer_values[0] = strength;
}

void propagation_enable(PropagationState* p, int enabled) {
    if (!p || (enabled != 0 && enabled != 1)) return;
    p->propagation_enabled = enabled;
}

int propagation_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(PropagationReportMsg)) {
        return -1;
    }
    PropagationReportMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    for (int i = 0; i < MAX_PROPAGATION_LAYERS; i++) {
        if (!propagation_unit(payload.layer_values[i])) return -1;
    }
    if (!propagation_unit(payload.signal_strength) ||
        !propagation_unit(payload.decay_rate) ||
        (payload.propagation_enabled != 0 &&
         payload.propagation_enabled != 1)) {
        return -1;
    }
    memcpy(propagation_state.layer_values, payload.layer_values,
           sizeof(propagation_state.layer_values));
    propagation_state.signal_strength = payload.signal_strength;
    propagation_state.decay_rate = payload.decay_rate;
    propagation_state.propagation_enabled =
        payload.propagation_enabled;
    return 0;
}

PropagationState* propagation_module_state(void) {
    return &propagation_state;
}

Module* propagation_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "propagation", &propagation_state,
                      propagation_init, propagation_run,
                      propagation_cleanup);
    }
    return &m;
}
