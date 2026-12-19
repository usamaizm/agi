#include "reproduction.h"

#include <math.h>
#include <string.h>

static ReproductionState reproduction_state = {0};

void reproduction_init(void* state_) {
    ReproductionState* r = (ReproductionState*)state_;
    if (!r) return;
    memset(r, 0, sizeof(*r));
}

void reproduction_run(void* state_) {
    (void)state_;
}

void reproduction_cleanup(void* state_) {
    reproduction_init(state_);
}

int reproduction_attempt(ReproductionState* r) {
    /* Refused until a real reproduction adapter exists:
     * counting an offspring here would fabricate one. */
    (void)r;
    return 0;
}

int reproduction_get_offspring_count(ReproductionState* r) {
    return r ? r->offspring_count : -1;
}

int reproduction_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(ReproductionReportMsg)) {
        return -1;
    }
    ReproductionReportMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    if ((payload.is_parent != 0 && payload.is_parent != 1) ||
        payload.offspring_count < 0 ||
        payload.offspring_count > MAX_OFFSPRING ||
        payload.is_parent != (payload.offspring_count > 0) ||
        !isfinite(payload.fitness) ||
        payload.fitness < 0.0f || payload.fitness > 1.0f ||
        payload.last_reproduction < 0 ||
        (payload.offspring_count > 0 &&
         payload.last_reproduction == 0) ||
        (payload.reproduction_enabled != 0 &&
         payload.reproduction_enabled != 1)) {
        return -1;
    }
    reproduction_state.is_parent = payload.is_parent;
    reproduction_state.offspring_count = payload.offspring_count;
    reproduction_state.fitness = payload.fitness;
    reproduction_state.last_reproduction =
        (time_t)payload.last_reproduction;
    reproduction_state.reproduction_enabled =
        payload.reproduction_enabled;
    return 0;
}

ReproductionState* reproduction_module_state(void) {
    return &reproduction_state;
}

Module* reproduction_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "reproduction", &reproduction_state,
                      reproduction_init, reproduction_run,
                      reproduction_cleanup);
    }
    return &m;
}
