#include "x_y_z.h"
#include <stdio.h>
#include <math.h>

void x_y_z_init(void* state) {
    XYZState* xyzs = (XYZState*)state;
    xyzs->x = 0;
    xyzs->y = 0;
    xyzs->z = 0;
    xyzs->magnitude = 0;
    xyzs->updates = 0;
}

void x_y_z_run(void* state) {
    XYZState* xyzs = (XYZState*)state;
    xyzs->updates++;
    double m = sqrt((double)(xyzs->x * xyzs->x + xyzs->y * xyzs->y + xyzs->z * xyzs->z));
    xyzs->magnitude = (int)m;
}

void x_y_z_cleanup(void* state) {
    (void)state;
}

void x_y_z_set(XYZState* xyzs, int x, int y, int z) {
    if (!xyzs) return;
    xyzs->x = x;
    xyzs->y = y;
    xyzs->z = z;
}

int x_y_z_magnitude(XYZState* xyzs) {
    return xyzs ? xyzs->magnitude : 0;
}

static XYZState x_y_z_state = {0};

XYZState* x_y_z_module_state(void) {
    return &x_y_z_state;
}

Module* x_y_z_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "x_y_z", &x_y_z_state, x_y_z_init, x_y_z_run, x_y_z_cleanup);
    }
    return &m;
}
