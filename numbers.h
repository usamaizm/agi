#ifndef NUMBERS_H
#define NUMBERS_H

#include "module.h"

#define MAX_NUMBERS 64



typedef struct {
    float values[MAX_NUMBERS];
    int count;
    float total;
    char last_op[16];
} NumbersState;

void numbers_init(void* state);
void numbers_run(void* state);
void numbers_cleanup(void* state);

int numbers_add(NumbersState* ns, float val);
float numbers_get(NumbersState* ns, int index);
float numbers_sum(NumbersState* ns);
float numbers_avg(NumbersState* ns);
float numbers_min(NumbersState* ns);
float numbers_max(NumbersState* ns);
void numbers_clear(NumbersState* ns);

NumbersState* numbers_module_state(void);
Module* numbers_module(void);

#endif
