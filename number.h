#ifndef NUMBER_H
#define NUMBER_H

#include "module.h"
#include "port.h"
#include <stdint.h>

typedef struct {
    int type; /* 0 = int, 1 = float */
    union {
        int i;
        float f;
    } value;
    char label[32];
    int convert_count;
} NumberState;

void number_init(void* state);
void number_run(void* state);
void number_cleanup(void* state);

/* A non-finite float is not recorded. Converting a
 * float outside int range saturates at INT_MIN/INT_MAX
 * (never undefined behavior) and counts the conversion. */
void number_set_int(NumberState* ns, int val);
void number_set_float(NumberState* ns, float val);
int number_get_int(NumberState* ns);
float number_get_float(NumberState* ns);
int number_get_type(NumberState* ns);

/* Binary MSG_NOTIFY payload for number_handle_message.
 * The unused value field must be exactly 0. */
typedef struct {
    int32_t type;          /* 0 = int, 1 = float */
    int32_t i;             /* value when type 0, else 0 */
    float f;               /* finite value when type 1, else 0 */
    char label[32];        /* non-empty, zero-padded */
    int32_t convert_count; /* >= 0, producer-reported */
} NumberReportMsg;

/* Real handler (dummy-handler tranche 16): MSG_NOTIFY
 * NumberReportMsg records the producer-reported number
 * exactly. Unknown types and malformed payloads reject
 * (-1) with state untouched. */
int number_handle_message(const Message* msg);

NumberState* number_module_state(void);
Module* number_module(void);

#endif
