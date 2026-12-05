#ifndef COMPLEX_NUM_H
#define COMPLEX_NUM_H

#include "module.h"
#include <math.h>

typedef struct {
    double re;
    double im;
    int operations;
    double last_magnitude;
    double last_phase;
} ComplexNumState;

void complex_num_init(void* state);
void complex_num_run(void* state);
void complex_num_cleanup(void* state);

void complex_num_set(ComplexNumState* cs, double re, double im);
double complex_num_magnitude(ComplexNumState* cs);
double complex_num_phase(ComplexNumState* cs);
int complex_num_operations(ComplexNumState* cs);

ComplexNumState* complex_num_module_state(void);
Module* complex_num_module(void);

#endif
