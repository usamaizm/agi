#ifndef RUNNING_H
#define RUNNING_H

#include "module.h"
#include "port.h"
#include <stdint.h>

typedef struct {
    float speed;
    float pace;
    float heart_rate_elevation;
    float stride_length;
    float endurance;
    int is_running;
} RunningState;

void running_init(void* state);
void running_run(void* state);
void running_cleanup(void* state);

void running_start(RunningState* r);
void running_stop(RunningState* r);
float running_get_pace(RunningState* r);
float running_get_endurance(RunningState* r);

/* Binary MSG_NOTIFY payload for running_handle_message. */
typedef struct {
    float speed;                /* finite, >= 0 */
    float pace;                 /* finite, >= 0 */
    float heart_rate_elevation; /* finite, >= 0 */
    float stride_length;        /* finite, >= 0 */
    float endurance;            /* finite, 0..100 */
    int32_t is_running;         /* 0 or 1; 0 requires speed/pace 0 */
} RunningReportMsg;

/* Real handler (dummy-handler tranche 6): MSG_NOTIFY with an exact
 * RunningReportMsg records the producer-reported run state
 * exactly. running_run no longer fabricates endurance/heart-rate
 * drift, and running_start no longer invents speed, pace,
 * heart-rate, or stride values. Any other type/size or
 * out-of-range field is rejected (-1) with state untouched. */
int running_handle_message(const Message* msg);

RunningState* running_module_state(void);
Module* running_module(void);

#endif
