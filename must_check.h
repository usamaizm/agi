#ifndef MUST_CHECK_H
#define MUST_CHECK_H

#include "module.h"
#include "port.h"
#include <stdint.h>

#ifdef __GNUC__
#define MUST_CHECK __attribute__((warn_unused_result))
#define NO_IGNORE __attribute__((warn_unused_result))
#else
#define MUST_CHECK
#define NO_IGNORE
#endif

typedef struct {
    int calls_made;
    int results_used;
    /* Exact remainder: calls_made - results_used. */
    int results_ignored;
    /* Last reported result; 0 while calls_made is 0. */
    int last_result;
} MustCheckState;

void must_check_init(void* state);
void must_check_run(void* state);
void must_check_cleanup(void* state);

/* a*b + a + b, saturated at INT_MAX/INT_MIN instead
 * of overflowing. Pure; counts nothing. */
MUST_CHECK int must_check_compute(int a, int b);
/* Input length, or -1 for NULL/empty input. Pure. */
MUST_CHECK int must_check_validate(const char* input);
/* Validates a requested size only: returns size when
 * positive, -1 otherwise. Allocates nothing. */
MUST_CHECK int must_check_allocate(int size);

/* Reported counts, or -1 for NULL/corrupt state. */
int must_check_used_count(MustCheckState* ms);
int must_check_ignored_count(MustCheckState* ms);

/* Binary MSG_NOTIFY payload for
 * must_check_handle_message: producer-reported call
 * totals, recorded exactly; nothing is called or
 * checked by message. Counts are >= 0 with calls_made
 * the exact sum of used and ignored; last_result is 0
 * while calls_made is 0. */
typedef struct {
    int32_t calls_made;      /* >= 0, exact sum */
    int32_t results_used;    /* >= 0, as reported */
    int32_t results_ignored; /* >= 0, as reported */
    int32_t last_result;     /* as reported */
} MustCheckReportMsg;

/* Real handler (dummy-handler tranche 29): MSG_NOTIFY
 * MustCheckReportMsg records the producer-reported
 * state exactly. Unknown types and malformed payloads
 * reject (-1) with state untouched. */
int must_check_handle_message(const Message* msg);

MustCheckState* must_check_module_state(void);
Module* must_check_module(void);

#endif
