#include "aspirations.h"

#include <limits.h>
#include <math.h>
#include <string.h>

static AspirationsState state = {0};

static int aspirations_unit(float value) {
    return isfinite(value) && value >= 0.0f && value <= 1.0f;
}

void aspirations_init(void* state_) {
    AspirationsState* a = (AspirationsState*)state_;
    if (!a) return;
    memset(a, 0, sizeof(*a));
}

void aspirations_run(void* state_) {
    /* Ticking decays no hope and raises no ambition. */
    (void)state_;
}

void aspirations_cleanup(void* state_) {
    aspirations_init(state_);
}

void aspirations_add(AspirationsState* a, const char* goal) {
    if (!a || !goal || goal[0] == '\0' ||
        a->aspiration_count < 0 ||
        a->aspiration_count >= INT_MAX) {
        return;
    }
    a->aspiration_count++;
}

float aspirations_progress(AspirationsState* a) {
    (void)a;
    return -1.0f; /* unreported: no completion data */
}

float aspirations_get_fulfillment(AspirationsState* a) {
    (void)a;
    return -1.0f; /* unreported: no completion data */
}

int aspirations_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(AspirationsReportMsg)) {
        return -1;
    }
    AspirationsReportMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    if (payload.aspiration_count < 0 ||
        !aspirations_unit(payload.hope_index) ||
        !aspirations_unit(payload.ambition_level) ||
        payload.timeline_horizon < 0) {
        return -1;
    }
    state.aspiration_count = payload.aspiration_count;
    state.hope_index = payload.hope_index;
    state.ambition_level = payload.ambition_level;
    state.timeline_horizon = payload.timeline_horizon;
    return 0;
}

AspirationsState* aspirations_module_state(void) {
    return &state;
}

Module* aspirations_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "aspirations", &state, aspirations_init,
                      aspirations_run, aspirations_cleanup);
    }
    return &m;
}
