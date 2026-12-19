#ifndef INT_H
#define INT_H

#include "module.h"
#include "port.h"
#include <stdint.h>

typedef struct {
    int value;
    int min;
    int max;
    int overflow_count;
    char label[32];
} IntState;

void int_init(void* state);
void int_run(void* state);
void int_cleanup(void* state);

/* Set/add/subtract saturate at min/max and count the
 * overflow exactly; they never wrap. set_range rejects
 * an inverted range and any range the current value
 * would fall outside, instead of clamping the value. */
void int_set(IntState* is, int val);
int int_get(IntState* is);
void int_add(IntState* is, int delta);
void int_sub(IntState* is, int delta);
void int_set_range(IntState* is, int min, int max);

/* Binary MSG_NOTIFY payload for int_handle_message. */
typedef struct {
    int32_t value;          /* min..max, producer-reported */
    int32_t min;            /* <= max */
    int32_t max;
    int32_t overflow_count; /* >= 0, producer-reported */
    char label[32];         /* non-empty, zero-padded */
} IntReportMsg;

/* Real handler (dummy-handler tranche 16): MSG_NOTIFY
 * IntReportMsg records the producer-reported int state
 * exactly. Unknown types and malformed payloads reject
 * (-1) with state untouched. */
int int_handle_message(const Message* msg);

IntState* int_module_state(void);
Module* int_module(void);

#endif
