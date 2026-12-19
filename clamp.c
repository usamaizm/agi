#include "clamp.h"
#include <limits.h>
#include <math.h>
#include <string.h>

static ClampState clamp_state = {0};

void clamp_init(void* state) {
    ClampState* c = (ClampState*)state;
    if (c) memset(c, 0, sizeof(*c));
}

void clamp_run(void* state) {
    (void)state;
}

void clamp_cleanup(void* state) {
    ClampState* c = (ClampState*)state;
    if (c) memset(c, 0, sizeof(*c));
}

static void record_count(ClampState* c) {
    if (c->clamp_count < INT_MAX) c->clamp_count++;
}

int clamp_int(int x, int lo, int hi) {
    if (lo > hi) return x;
    ClampState* c = clamp_module_state();
    record_count(c);
    c->last_lo = lo;
    c->last_hi = hi;
    c->last_val = x;
    if (x < lo) return lo;
    if (x > hi) return hi;
    return x;
}

float clamp_float(float x, float lo, float hi) {
    if (!isfinite(x) || !isfinite(lo) || !isfinite(hi) || lo > hi) {
        return x;
    }
    ClampState* c = clamp_module_state();
    record_count(c);
    /* Recorded in float fields exactly; the int fields are
     * not a truncated copy of a float operation. */
    c->last_lo_f = lo;
    c->last_hi_f = hi;
    c->last_val_f = x;
    if (x < lo) return lo;
    if (x > hi) return hi;
    return x;
}

int clamp_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(ClampReportMsg)) {
        return -1;
    }
    ClampReportMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    int32_t expected = payload.val < payload.lo ? payload.lo
                       : payload.val > payload.hi ? payload.hi
                                                  : payload.val;
    if (payload.lo > payload.hi || payload.result != expected ||
        clamp_state.clamp_count >= INT_MAX) {
        return -1;
    }
    clamp_state.clamp_count++;
    clamp_state.last_lo = (int)payload.lo;
    clamp_state.last_hi = (int)payload.hi;
    clamp_state.last_val = (int)payload.val;
    return 0;
}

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
