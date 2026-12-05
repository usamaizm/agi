#ifndef X_Y_H
#define X_Y_H

#include "module.h"

typedef struct {
    int x;
    int y;
    int sum;
    int product;
    int updates;
} XYState;

void x_y_init(void* state);
void x_y_run(void* state);
void x_y_cleanup(void* state);

void x_y_set(XYState* xys, int x, int y);
int x_y_sum(XYState* xys);
int x_y_product(XYState* xys);

XYState* x_y_module_state(void);
Module* x_y_module(void);

#endif
