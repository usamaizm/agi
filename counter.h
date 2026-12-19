#ifndef COUNTER_H
#define COUNTER_H

#include "module.h"
#include "port.h"
#include <stdint.h>

enum {
    CTR_EXAMPLE = __COUNTER__,
    CTR_EXAMPLE2 = __COUNTER__
};

typedef struct {
    int count;
    int max;
    int wrap_enabled;
} CounterState;

void counter_init(void* state);
void counter_run(void* state);
void counter_cleanup(void* state);

/* Increment/decrement move exactly one step within
 * 0..max; at a bound they wrap only when wrap_enabled is
 * set, otherwise the count stays. An invalid state
 * (max < 0, count outside 0..max, wrap not 0/1) is
 * left untouched. */
void counter_increment(CounterState* cs);
void counter_decrement(CounterState* cs);
int counter_get(CounterState* cs);

/* Binary MSG_NOTIFY payload for counter_handle_message. */
typedef struct {
    int32_t count;        /* 0..max, producer-reported */
    int32_t max;          /* >= 0, producer-reported */
    int32_t wrap_enabled; /* exactly 0 or 1 */
} CounterReportMsg;

/* Real handler (dummy-handler tranche 16): MSG_NOTIFY
 * CounterReportMsg records the producer-reported counter
 * exactly. Unknown types and malformed payloads reject
 * (-1) with state untouched. */
int counter_handle_message(const Message* msg);

CounterState* counter_module_state(void);
Module* counter_module(void);

#endif
