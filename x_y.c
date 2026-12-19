#include "x_y.h"

#include <limits.h>
#include <string.h>

static XYState state = {0};

void x_y_init(void* state_) {
    XYState* xys = (XYState*)state_;
    if (!xys) return;
    memset(xys, 0, sizeof(XYState));
}

void x_y_run(void* state_) {
    /* Ticking updates and derives nothing. */
    (void)state_;
}

void x_y_cleanup(void* state_) {
    x_y_init(state_);
}

void x_y_set(XYState* xys, int x, int y) {
    if (!xys || xys->updates < 0 || xys->updates >= INT_MAX) return;
    int64_t sum = (int64_t)x + (int64_t)y;
    int64_t product = (int64_t)x * (int64_t)y;
    if (sum < INT_MIN || sum > INT_MAX ||
        product < INT_MIN || product > INT_MAX) {
        return;
    }
    xys->x = x;
    xys->y = y;
    xys->sum = (int)sum;
    xys->product = (int)product;
    xys->updates++;
}

int x_y_sum(XYState* xys) {
    return xys ? xys->sum : -1;
}

int x_y_product(XYState* xys) {
    return xys ? xys->product : -1;
}

int x_y_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(XYReportMsg)) {
        return -1;
    }
    XYReportMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    if (payload.updates < 0 ||
        (int64_t)payload.x + (int64_t)payload.y != payload.sum ||
        (int64_t)payload.x * (int64_t)payload.y != payload.product) {
        return -1;
    }
    state.x = payload.x;
    state.y = payload.y;
    state.sum = payload.sum;
    state.product = payload.product;
    state.updates = payload.updates;
    return 0;
}

XYState* x_y_module_state(void) {
    return &state;
}

Module* x_y_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "x_y", &state, x_y_init, x_y_run,
                      x_y_cleanup);
    }
    return &m;
}
