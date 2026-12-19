#ifndef VALUE_H
#define VALUE_H

#include "module.h"
#include "port.h"
#include <stdint.h>

typedef union {
    int i;
    float f;
    unsigned char bytes[4];
} ValueData;

typedef struct {
    ValueData value;
    int last_field; /* -1 none, 0 int, 1 float */
    /* Counts sets (each explicit set or reported set
     * total), not only field-changing conversions. */
    int conversions;
} ValueState;

void value_init(void* state);
void value_run(void* state);
void value_cleanup(void* state);

/* A set records exactly into the union and counts one
 * set; a non-finite float, or a set that would overflow
 * the count, leaves state untouched. */
void value_set_int(ValueState* ass, int i);
void value_set_float(ValueState* ass, float f);
/* Raw union views. NULL returns 0, indistinguishable
 * from a stored 0 (signature has no error channel). */
int value_get_int(ValueState* ass);
float value_get_float(ValueState* ass);
/* Set count, or -1 for NULL/corrupt state. */
int value_conversions(ValueState* ass);

/* Binary MSG_NOTIFY payload for value_handle_message:
 * producer-reported union state, recorded exactly; no
 * value is set or converted by message. last_field -1
 * carries both values 0 and conversions 0; 0 carries
 * float_value 0; 1 carries int_value 0 and a finite
 * float_value; a reported field requires conversions
 * > 0. */
typedef struct {
    int32_t last_field;  /* -1 none, 0 int, 1 float */
    int32_t int_value;   /* as reported */
    float float_value;   /* as reported, finite */
    int32_t conversions; /* >= 0, as reported */
} ValueReportMsg;

/* Real handler (dummy-handler tranche 28): MSG_NOTIFY
 * ValueReportMsg records the producer-reported state
 * exactly. Unknown types and malformed payloads reject
 * (-1) with state untouched. */
int value_handle_message(const Message* msg);

ValueState* value_module_state(void);
Module* value_module(void);

#endif
