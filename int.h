#ifndef INT_H
#define INT_H

#include "module.h"

typedef struct {
    int value;
    int min;
    int max;
    int overflow_count;
    char label[32];
} IntState;

void int_init(void* state);
void int_run(void* state);
void int_cleanup(void* state);

void int_set(IntState* is, int val);
int int_get(IntState* is);
void int_add(IntState* is, int delta);
void int_sub(IntState* is, int delta);
void int_set_range(IntState* is, int min, int max);

IntState* int_module_state(void);
Module* int_module(void);

#endif
