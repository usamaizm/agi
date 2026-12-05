#include "complex_num.h"
#include <stdio.h>
#include <math.h>

static double complex_magnitude(double re, double im) {
    return sqrt(re * re + im * im);
}

static double complex_phase(double re, double im) {
    return atan2(im, re);
}

void complex_num_init(void* state) {
    ComplexNumState* cs = (ComplexNumState*)state;
    cs->re = 0.0;
    cs->im = 0.0;
    cs->operations = 0;
    cs->last_magnitude = 0.0;
    cs->last_phase = 0.0;
}

void complex_num_run(void* state) {
    ComplexNumState* cs = (ComplexNumState*)state;

    complex_num_set(cs, 3.0, 4.0);
    double mag = complex_num_magnitude(cs);
    double phase = complex_num_phase(cs);

    double sum_re = cs->re + 1.0;
    double sum_im = cs->im + 1.0;
    cs->operations += 2;
    cs->last_magnitude = complex_magnitude(sum_re, sum_im);
    cs->last_phase = complex_phase(sum_re, sum_im);

    printf("[complex_num] z = %.1f%+.1fi\n", cs->re, cs->im);
    printf("[complex_num] magnitude=%.2f phase=%.2f rad\n", mag, phase);
    printf("[complex_num] + (1+i) = %.1f%+.1fi |sum|=%.2f\n",
           sum_re, sum_im, cs->last_magnitude);
}

void complex_num_cleanup(void* state) {
    (void)state;
}

void complex_num_set(ComplexNumState* cs, double re, double im) {
    if (!cs) return;
    cs->re = re;
    cs->im = im;
    cs->operations++;
}

double complex_num_magnitude(ComplexNumState* cs) {
    if (!cs) return 0.0;
    cs->operations++;
    return complex_magnitude(cs->re, cs->im);
}

double complex_num_phase(ComplexNumState* cs) {
    if (!cs) return 0.0;
    cs->operations++;
    return complex_phase(cs->re, cs->im);
}

int complex_num_operations(ComplexNumState* cs) {
    return cs ? cs->operations : 0;
}

static ComplexNumState state = {0};

ComplexNumState* complex_num_module_state(void) {
    return &state;
}

Module* complex_num_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "complex_num", &state,
                      complex_num_init, complex_num_run, complex_num_cleanup);
    }
    return &m;
}
