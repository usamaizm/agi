#ifndef X_H
#define X_H

#include "module.h"

typedef struct {
    int value;
    int calls;
    char label[32];
} XState;

void x_init(void* state);
void x_run(void* state);
void x_cleanup(void* state);

void x_set(XState* xs, int value);
int x_get(XState* xs);

XState* x_module_state(void);
Module* x_module(void);

#endif
