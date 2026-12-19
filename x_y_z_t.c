#include "x_y_z_t.h"

#include <limits.h>
#include <string.h>

static XYZTState state = {0};

void x_y_z_t_init(void* state_) {
    XYZTState* xyzts = (XYZTState*)state_;
    if (!xyzts) return;
    memset(xyzts, 0, sizeof(XYZTState));
}

void x_y_z_t_run(void* state_) {
    /* Ticking updates and derives nothing. */
    (void)state_;
}

void x_y_z_t_cleanup(void* state_) {
    x_y_z_t_init(state_);
}

void x_y_z_t_set(XYZTState* xyzts, int x, int y, int z, int t) {
    if (!xyzts || xyzts->updates < 0 ||
        xyzts->updates >= INT_MAX) {
        return;
    }
    int64_t sum = (int64_t)x + (int64_t)y + (int64_t)z + (int64_t)t;
    if (sum < INT_MIN || sum > INT_MAX) return;
    xyzts->x = x;
    xyzts->y = y;
    xyzts->z = z;
    xyzts->t = t;
    xyzts->sum = (int)sum;
    xyzts->updates++;
}

int x_y_z_t_sum(XYZTState* xyzts) {
    return xyzts ? xyzts->sum : -1;
}

int x_y_z_t_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(XYZTReportMsg)) {
        return -1;
    }
    XYZTReportMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    if (payload.updates < 0 ||
        (int64_t)payload.x + (int64_t)payload.y +
                (int64_t)payload.z + (int64_t)payload.t !=
            payload.sum) {
        return -1;
    }
    state.x = payload.x;
    state.y = payload.y;
    state.z = payload.z;
    state.t = payload.t;
    state.sum = payload.sum;
    state.updates = payload.updates;
    return 0;
}

XYZTState* x_y_z_t_module_state(void) {
    return &state;
}

Module* x_y_z_t_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "x_y_z_t", &state, x_y_z_t_init,
                      x_y_z_t_run, x_y_z_t_cleanup);
    }
    return &m;
}
