#include "x_y_z.h"

#include <limits.h>
#include <math.h>
#include <string.h>

static XYZState state = {0};

static int exact_magnitude(int x, int y, int z, int* out) {
    long double norm = sqrtl((long double)x * (long double)x +
                             (long double)y * (long double)y +
                             (long double)z * (long double)z);
    if (!(norm >= 0.0L) || norm > (long double)INT_MAX) return -1;
    *out = (int)norm;
    return 0;
}

void x_y_z_init(void* state_) {
    XYZState* xyzs = (XYZState*)state_;
    if (!xyzs) return;
    memset(xyzs, 0, sizeof(XYZState));
}

void x_y_z_run(void* state_) {
    /* Ticking updates and derives nothing. */
    (void)state_;
}

void x_y_z_cleanup(void* state_) {
    x_y_z_init(state_);
}

void x_y_z_set(XYZState* xyzs, int x, int y, int z) {
    if (!xyzs || xyzs->updates < 0 || xyzs->updates >= INT_MAX) return;
    int magnitude = 0;
    if (exact_magnitude(x, y, z, &magnitude) != 0) return;
    xyzs->x = x;
    xyzs->y = y;
    xyzs->z = z;
    xyzs->magnitude = magnitude;
    xyzs->updates++;
}

int x_y_z_magnitude(XYZState* xyzs) {
    return xyzs ? xyzs->magnitude : -1;
}

int x_y_z_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(XYZReportMsg)) {
        return -1;
    }
    XYZReportMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    int magnitude = 0;
    if (payload.updates < 0 ||
        exact_magnitude(payload.x, payload.y, payload.z,
                        &magnitude) != 0 ||
        payload.magnitude != magnitude) {
        return -1;
    }
    state.x = payload.x;
    state.y = payload.y;
    state.z = payload.z;
    state.magnitude = payload.magnitude;
    state.updates = payload.updates;
    return 0;
}

XYZState* x_y_z_module_state(void) {
    return &state;
}

Module* x_y_z_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "x_y_z", &state, x_y_z_init, x_y_z_run,
                      x_y_z_cleanup);
    }
    return &m;
}
