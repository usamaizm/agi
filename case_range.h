#ifndef CASE_RANGE_H
#define CASE_RANGE_H

#include "module.h"
#include "port.h"
#include <stdint.h>

typedef struct {
    int total_calls;
    int range_a_hits; /* 0..9 "digit" */
    int range_b_hits; /* 10..19 "teens" */
    int range_c_hits; /* 20..100 "score" */
    /* Last classified input; 0 while total_calls is 0. */
    int last_input;
    /* Category of last_input; empty while total_calls
     * is 0. Inputs outside every range are "other" and
     * count only in total_calls. */
    char last_category[16];
} CaseRangeState;

void case_range_init(void* state);
void case_range_run(void* state);
void case_range_cleanup(void* state);

/* Classify value, recording the call exactly; counts
 * saturate at INT_MAX instead of wrapping. NULL state
 * returns "error" and records nothing. */
const char* case_range_classify(CaseRangeState* crs, int value);

/* Binary MSG_NOTIFY payload for
 * case_range_handle_message: producer-reported
 * classification totals, recorded exactly; nothing is
 * classified by message. Counts are >= 0 with the
 * range hits summing to at most total_calls;
 * last_category is the exact category of last_input
 * (empty, with last_input 0, while total_calls is 0),
 * and a ranged last category requires a hit in its
 * range. */
typedef struct {
    int32_t total_calls;  /* >= 0, as reported */
    int32_t range_a_hits; /* >= 0, as reported */
    int32_t range_b_hits; /* >= 0, as reported */
    int32_t range_c_hits; /* >= 0, as reported */
    int32_t last_input;   /* as reported */
    char last_category[16]; /* zero-padded */
} CaseRangeReportMsg;

/* Real handler (dummy-handler tranche 29): MSG_NOTIFY
 * CaseRangeReportMsg records the producer-reported
 * state exactly. Unknown types and malformed payloads
 * reject (-1) with state untouched. */
int case_range_handle_message(const Message* msg);

CaseRangeState* case_range_module_state(void);
Module* case_range_module(void);

#endif
