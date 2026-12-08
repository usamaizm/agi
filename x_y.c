#include "x_y.h"
#include <stdio.h>

void x_y_init(void* state) {
    XYState* xys = (XYState*)state;
    xys->x = 0;
    xys->y = 0;
    xys->sum = 0;
    xys->product = 0;
    xys->updates = 0;
}

void x_y_run(void* state) {
    XYState* xys = (XYState*)state;
    xys->updates++;
    xys->sum = xys->x + xys->y;
    xys->product = xys->x * xys->y;
}

void x_y_cleanup(void* state) {
    (void)state;
}

void x_y_set(XYState* xys, int x, int y) {
    if (!xys) return;
    xys->x = x;
    xys->y = y;
}

int x_y_sum(XYState* xys) {
    return xys ? xys->sum : 0;
}

int x_y_product(XYState* xys) {
    return xys ? xys->product : 0;
}

static XYState x_y_state = {0};

XYState* x_y_module_state(void) {
    return &x_y_state;
}

Module* x_y_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "x_y", &x_y_state, x_y_init, x_y_run, x_y_cleanup);
    }
    return &m;
}
