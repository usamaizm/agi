#ifndef COMPLEX_NUMBERS_H
#define COMPLEX_NUMBERS_H

#include "module.h"
#include <math.h>

typedef struct {
    double re;
    double im;
    int operations;
    double last_magnitude;
    double last_phase;
} ComplexNumbersState;

void complex_numbers_init(void* state);
void complex_numbers_run(void* state);
void complex_numbers_cleanup(void* state);

void complex_numbers_set(ComplexNumbersState* cs, double re, double im);
double complex_numbers_magnitude(ComplexNumbersState* cs);
double complex_numbers_phase(ComplexNumbersState* cs);
int complex_numbers_operations(ComplexNumbersState* cs);

ComplexNumbersState* complex_numbers_module_state(void);
Module* complex_numbers_module(void);

#endif
