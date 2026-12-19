#ifndef CONFUSION_H
#define CONFUSION_H

#include "module.h"
#include "port.h"
#include <time.h>

#define MAX_AMBIGUITIES 8

typedef struct {
    float confusion_level;
    float clarity_threshold;
    int ambiguous_count;
    time_t last_clarification;
    int need_input;
} ConfusionState;

/* Init leaves level/threshold unreported (-1) and the
 * clarification time unset (0); nothing is measured or
 * clarified at init. Cleanup resets via init. */
void confusion_init(void* state);
void confusion_run(void* state);
void confusion_cleanup(void* state);

/* NULL returns 0 (established contract); a valid state
 * returns its level exactly, -1 while unreported. */
float confusion_get_level(ConfusionState* c);
/* Explicit resolution only: halves a reported level,
 * clears ambiguity/input flags, stamps the real time.
 * Invalid or unreported state is left untouched. */
void confusion_resolve(ConfusionState* c);

/* Binary MSG_NOTIFY payload: records the producer-reported
 * totals exactly. Level/threshold are -1 (unreported) or
 * finite in [0,1], never clamped; need_input is exactly
 * 0/1 and requires a reported level; last_clarification
 * is 0 (unreported) or a positive time. Nothing is
 * clarified or resolved by message. */
typedef struct {
    float confusion_level;
    float clarity_threshold;
    int32_t ambiguous_count;
    int32_t need_input;
    int64_t last_clarification;
} ConfusionReportMsg;

/* Real handler (dummy-handler tranche 41): MSG_NOTIFY
 * ConfusionReportMsg records producer-reported totals.
 * Unknown types and malformed payloads reject (-1) with
 * state untouched. */
int confusion_handle_message(const Message* msg);

ConfusionState* confusion_module_state(void);
Module* confusion_module(void);

#endif
