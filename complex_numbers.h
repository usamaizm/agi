#ifndef COMPLEX_NUMBERS_H
#define COMPLEX_NUMBERS_H

#include "module.h"
#include "port.h"
#include <math.h>
#include <stdint.h>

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

/* Records a finite value exactly, counts one operation,
 * and derives last_magnitude/last_phase from it. A
 * non-finite value, or a set that would overflow the
 * count, leaves state untouched. */
void complex_numbers_set(ComplexNumbersState* cs, double re, double im);
/* Derived magnitude/phase; getters count no operation.
 * NULL (or non-finite state) returns -1 / NAN. */
double complex_numbers_magnitude(ComplexNumbersState* cs);
double complex_numbers_phase(ComplexNumbersState* cs);
/* Operation count, or -1 for NULL/corrupt state. */
int complex_numbers_operations(ComplexNumbersState* cs);

/* Binary MSG_NOTIFY payload for
 * complex_numbers_handle_message: producer-reported
 * value, recorded exactly; nothing is computed by
 * message beyond validating that last_magnitude and
 * last_phase are consistent with re/im (1e-9 relative
 * tolerance). operations 0 carries re == im ==
 * last_magnitude == last_phase == 0; all doubles must
 * be finite. */
typedef struct {
    double re;             /* finite, as reported */
    double im;             /* finite, as reported */
    int32_t operations;    /* >= 0, as reported */
    double last_magnitude; /* finite, consistent */
    double last_phase;     /* finite, consistent */
} ComplexReportMsg;

/* Real handler (dummy-handler tranche 28): MSG_NOTIFY
 * ComplexReportMsg records the producer-reported value
 * exactly. Unknown types and malformed payloads reject
 * (-1) with state untouched. */
int complex_numbers_handle_message(const Message* msg);

ComplexNumbersState* complex_numbers_module_state(void);
Module* complex_numbers_module(void);

#endif
