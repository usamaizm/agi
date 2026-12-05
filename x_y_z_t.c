#include "x_y_z_t.h"
#include <stdio.h>

void x_y_z_t_init(void* state) {
    XYZTState* xyzts = (XYZTState*)state;
    xyzts->x = 0;
    xyzts->y = 0;
    xyzts->z = 0;
    xyzts->t = 0;
    xyzts->sum = 0;
    xyzts->updates = 0;
}

void x_y_z_t_run(void* state) {
    XYZTState* xyzts = (XYZTState*)state;
    xyzts->updates++;
    xyzts->sum = xyzts->x + xyzts->y + xyzts->z + xyzts->t;
}

void x_y_z_t_cleanup(void* state) {
    (void)state;
}

void x_y_z_t_set(XYZTState* xyzts, int x, int y, int z, int t) {
    if (!xyzts) return;
    xyzts->x = x;
    xyzts->y = y;
    xyzts->z = z;
    xyzts->t = t;
}

int x_y_z_t_sum(XYZTState* xyzts) {
    return xyzts ? xyzts->sum : 0;
}

static XYZTState state = {0};

XYZTState* x_y_z_t_module_state(void) {
    return &state;
}

Module* x_y_z_t_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "x_y_z_t", &state, x_y_z_t_init, x_y_z_t_run, x_y_z_t_cleanup);
    }
    return &m;
}
