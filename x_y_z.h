#ifndef X_Y_Z_H
#define X_Y_Z_H

#include "module.h"

typedef struct {
    int x;
    int y;
    int z;
    int magnitude;
    int updates;
} XYZState;

void x_y_z_init(void* state);
void x_y_z_run(void* state);
void x_y_z_cleanup(void* state);

void x_y_z_set(XYZState* xyzs, int x, int y, int z);
int x_y_z_magnitude(XYZState* xyzs);

XYZState* x_y_z_module_state(void);
Module* x_y_z_module(void);

#endif
