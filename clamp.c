#include "clamp.h"
#include "context.h"
#include <stdlib.h>

void clamp_init(void* state) {
    ClampState* c = (ClampState*)state;
    c->clamp_count = 0;
    c->last_lo = 0;
    c->last_hi = 0;
    c->last_val = 0;
}

void clamp_run(void* state) {
    ClampState* c = (ClampState*)state;
    SystemContext* ctx = agi_context();
    if (!c || !ctx) return;
    if (c->clamp_count > 0) {
        context_add_reward(0.05f, 0);
    }
}

void clamp_cleanup(void* state) {
    (void)state;
}

int clamp_int(int x, int lo, int hi) {
    ClampState* c = clamp_module_state();
    c->clamp_count++;
    c->last_lo = lo;
    c->last_hi = hi;
    c->last_val = x;
    if (x < lo) return lo;
    if (x > hi) return hi;
    return x;
}

float clamp_float(float x, float lo, float hi) {
    ClampState* c = clamp_module_state();
    c->clamp_count++;
    c->last_lo = (int)lo;
    c->last_hi = (int)hi;
    c->last_val = (int)x;
    if (x < lo) return lo;
    if (x > hi) return hi;
    return x;
}

static ClampState clamp_state = {0};

ClampState* clamp_module_state(void) {
    return &clamp_state;
}

Module* clamp_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "clamp", &clamp_state, clamp_init, clamp_run, clamp_cleanup);
    }
    return &m;
}
