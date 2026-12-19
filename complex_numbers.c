#include "complex_numbers.h"
#include <limits.h>
#include <math.h>
#include <string.h>

static ComplexNumbersState state = {0};

static int complex_close(double reported, double derived) {
    double scale = fabs(derived) > 1.0 ? fabs(derived) : 1.0;
    return fabs(reported - derived) <= 1e-9 * scale;
}

static int complex_report_valid(const ComplexReportMsg* m) {
    if (!isfinite(m->re) || !isfinite(m->im) ||
        !isfinite(m->last_magnitude) ||
        !isfinite(m->last_phase) || m->operations < 0) {
        return 0;
    }
    if (m->operations == 0) {
        return m->re == 0.0 && m->im == 0.0 &&
               m->last_magnitude == 0.0 && m->last_phase == 0.0;
    }
    return complex_close(m->last_magnitude, hypot(m->re, m->im)) &&
           complex_close(m->last_phase, atan2(m->im, m->re));
}

void complex_numbers_init(void* state_arg) {
    if (!state_arg) return;
    memset(state_arg, 0, sizeof(ComplexNumbersState));
}

void complex_numbers_run(void* state_arg) {
    /* Ticking sets and computes nothing. */
    (void)state_arg;
}

void complex_numbers_cleanup(void* state_arg) {
    complex_numbers_init(state_arg);
}

void complex_numbers_set(ComplexNumbersState* cs, double re, double im) {
    if (!cs || !isfinite(re) || !isfinite(im) ||
        cs->operations < 0 || cs->operations >= INT_MAX) {
        return;
    }
    cs->re = re;
    cs->im = im;
    cs->operations++;
    cs->last_magnitude = hypot(re, im);
    cs->last_phase = atan2(im, re);
}

double complex_numbers_magnitude(ComplexNumbersState* cs) {
    if (!cs || !isfinite(cs->re) || !isfinite(cs->im)) {
        return -1.0;
    }
    return hypot(cs->re, cs->im);
}

double complex_numbers_phase(ComplexNumbersState* cs) {
    if (!cs || !isfinite(cs->re) || !isfinite(cs->im)) {
        return NAN;
    }
    return atan2(cs->im, cs->re);
}

int complex_numbers_operations(ComplexNumbersState* cs) {
    if (!cs || cs->operations < 0) return -1;
    return cs->operations;
}

int complex_numbers_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(ComplexReportMsg)) {
        return -1;
    }
    ComplexReportMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    if (!complex_report_valid(&payload)) return -1;
    memset(&state, 0, sizeof(state));
    state.re = payload.re;
    state.im = payload.im;
    state.operations = payload.operations;
    state.last_magnitude = payload.last_magnitude;
    state.last_phase = payload.last_phase;
    return 0;
}

ComplexNumbersState* complex_numbers_module_state(void) {
    return &state;
}

Module* complex_numbers_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "complex_numbers", &state,
                      complex_numbers_init, complex_numbers_run,
                      complex_numbers_cleanup);
    }
    return &m;
}
