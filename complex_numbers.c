#include "complex_numbers.h"
#include <stdio.h>
#include <math.h>

static double complex_magnitude(double re, double im) {
    return sqrt(re * re + im * im);
}

static double complex_phase(double re, double im) {
    return atan2(im, re);
}

void complex_numbers_init(void* state) {
    ComplexNumbersState* cs = (ComplexNumbersState*)state;
    cs->re = 0.0;
    cs->im = 0.0;
    cs->operations = 0;
    cs->last_magnitude = 0.0;
    cs->last_phase = 0.0;
}

void complex_numbers_run(void* state) {
    ComplexNumbersState* cs = (ComplexNumbersState*)state;

    complex_numbers_set(cs, 3.0, 4.0);
    double mag = complex_numbers_magnitude(cs);
    double phase = complex_numbers_phase(cs);

    double sum_re = cs->re + 1.0;
    double sum_im = cs->im + 1.0;
    cs->operations += 2;
    cs->last_magnitude = complex_magnitude(sum_re, sum_im);
    cs->last_phase = complex_phase(sum_re, sum_im);

    printf("[complex_numbers] z = %.1f%+.1fi\n", cs->re, cs->im);
    printf("[complex_numbers] magnitude=%.2f phase=%.2f rad\n", mag, phase);
    printf("[complex_numbers] + (1+i) = %.1f%+.1fi |sum|=%.2f\n",
           sum_re, sum_im, cs->last_magnitude);
}

void complex_numbers_cleanup(void* state) {
    (void)state;
}

void complex_numbers_set(ComplexNumbersState* cs, double re, double im) {
    if (!cs) return;
    cs->re = re;
    cs->im = im;
    cs->operations++;
}

double complex_numbers_magnitude(ComplexNumbersState* cs) {
    if (!cs) return 0.0;
    cs->operations++;
    return complex_magnitude(cs->re, cs->im);
}

double complex_numbers_phase(ComplexNumbersState* cs) {
    if (!cs) return 0.0;
    cs->operations++;
    return complex_phase(cs->re, cs->im);
}

int complex_numbers_operations(ComplexNumbersState* cs) {
    return cs ? cs->operations : 0;
}

static ComplexNumbersState state = {0};

ComplexNumbersState* complex_numbers_module_state(void) {
    return &state;
}

Module* complex_numbers_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "complex_num", &state,
                      complex_numbers_init, complex_numbers_run, complex_numbers_cleanup);
    }
    return &m;
}
