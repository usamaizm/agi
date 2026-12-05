#ifndef X_Y_Z_T_H
#define X_Y_Z_T_H

#include "module.h"

typedef struct {
    int x;
    int y;
    int z;
    int t;
    int sum;
    int updates;
} XYZTState;

void x_y_z_t_init(void* state);
void x_y_z_t_run(void* state);
void x_y_z_t_cleanup(void* state);

void x_y_z_t_set(XYZTState* xyzts, int x, int y, int z, int t);
int x_y_z_t_sum(XYZTState* xyzts);

XYZTState* x_y_z_t_module_state(void);
Module* x_y_z_t_module(void);

#endif
