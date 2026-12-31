#ifndef VITALS_H
#define VITALS_H

/*
 * vitals.h — runtime health measurements.
 * Floating-point measurements are NAN until a trustworthy platform
 * source is connected; consumers must check isfinite() before use.
 */

#include "module.h"
#include "port.h"
#include <stdint.h>

#define MAX_HEALTH_CHECKS 8

typedef struct {
    float cpu_load;
    float memory_usage;
    float temperature;
    float uptime_hours;
    int tick_count;
    int error_count;
    int recovery_count;
    int initialized;
} VitalsState;

void vitals_init(void* state);
void vitals_run(void* state);
void vitals_cleanup(void* state);

/* Returns NAN when any required measurement is unavailable. */
float vitals_get_health_score(VitalsState* v);

/* Binary MSG_NOTIFY payload for vitals_handle_message. All
 * measurements are producer-reported and normalized as
 * vitals_get_health_score expects. */
typedef struct {
    float cpu_load;     /* finite, 0..1 */
    float memory_usage; /* finite, 0..1 */
    float temperature;  /* finite, 0..1 (normalized) */
    float uptime_hours; /* finite, >= 0 */
} VitalsReportMsg;

/* Real handler (dummy-handler tranche 6): MSG_NOTIFY with an exact
 * VitalsReportMsg records producer-reported measurements and marks
 * the state initialized; tick/error/recovery counts are untouched.
 * Until such a report arrives the NAN unavailable sentinel stands
 * and vitals_run synthesizes nothing. Any other type/size or
 * out-of-range field is rejected (-1) with state untouched. */
#define VITALS_CMD_MAGIC 0x56495431u
typedef enum { VITALS_CMD_REPORT=1, VITALS_CMD_SCORE=2, VITALS_CMD_ERROR=3, VITALS_CMD_RECOVERY=4 } VitalsCmdOp;
typedef struct { uint32_t magic; int32_t op; float cpu_load; float memory_usage; float temperature; float uptime_hours; } VitalsCmdMsg;
/* MSG_REQUEST (handler tranche 4): REPORT records measurements;
 * SCORE 0 only when finite (else unavailable -1); ERROR/RECOVERY
 * count real events. Fail-closed. */
int vitals_handle_message(const Message* msg);

VitalsState* vitals_module_state(void);
Module* vitals_module(void);

#endif
