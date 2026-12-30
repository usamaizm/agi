#ifndef SENSE_H
#define SENSE_H

/*
 * sense.h — aggregate of fresh sensor readings.
 *
 * Tracks the average of readings actually taken this tick;
 * when nothing was read, the value is left alone — no
 * fabricated average. Fed by sensors_run.
 */

#include "module.h"
#include "port.h"
#include <stdint.h>
#include <time.h>
#include <stdbool.h>
#include <time.h>

typedef struct {
    float value;
    time_t timestamp;
} SenseState;

void sense_init(void* state);
void sense_run(void* state);
void sense_cleanup(void* state);

void sense_update_value(float value);

/* Binary MSG_NOTIFY payload for sense_handle_message. */
typedef struct {
    float value; /* finite; sensor scale is producer-defined */
} SenseReadingMsg;

/* Real handler (dummy-handler tranche 6): MSG_NOTIFY with an exact
 * SenseReadingMsg records a producer-reported aggregate reading via
 * sense_update_value (the same path sensors_run feeds). Any other
 * type/size or a non-finite value is rejected (-1) with state
 * untouched. */
#define SENSE_CMD_MAGIC 0x53454E31u
typedef enum { SENSE_CMD_UPDATE=1, SENSE_CMD_QUERY_VALUE=2 } SenseCmdOp;
typedef struct { uint32_t magic; int32_t op; float value; } SenseCmdMsg;
/* Tranche 9: MSG_REQUEST update (finite) / query-value (0 iff
 * exact match). Remote rejects. */
int sense_handle_message(const Message* msg);
SenseState* sense_module_state(void);
Module* sense_module(void);

#endif
