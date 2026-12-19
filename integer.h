#ifndef INTEGER_H
#define INTEGER_H

#include "module.h"
#include "port.h"
#include <stdint.h>

typedef struct {
    int64_t value;
    int64_t min;
    int64_t max;
    int precision;
    int overflow_count;
    int flags;
} IntegerState;

void integer_init(void* state);
void integer_run(void* state);
void integer_cleanup(void* state);

/* Set/add/multiply saturate at min/max and count the
 * overflow exactly; they never wrap. */
void integer_set(IntegerState* is, int64_t val);
int64_t integer_get(IntegerState* is);
void integer_add(IntegerState* is, int64_t delta);
void integer_multiply(IntegerState* is, int64_t factor);

/* Binary MSG_NOTIFY payload for integer_handle_message. */
typedef struct {
    int64_t value;          /* min..max, producer-reported */
    int64_t min;            /* <= max */
    int64_t max;
    int32_t precision;      /* >= 0, producer-reported */
    int32_t overflow_count; /* >= 0, producer-reported */
    int32_t flags;          /* producer-reported */
} IntegerReportMsg;

/* Real handler (dummy-handler tranche 16): MSG_NOTIFY
 * IntegerReportMsg records the producer-reported integer
 * state exactly. Unknown types and malformed payloads
 * reject (-1) with state untouched. */
int integer_handle_message(const Message* msg);

IntegerState* integer_module_state(void);
Module* integer_module(void);

#endif
