#ifndef WALKING_H
#define WALKING_H

#include "module.h"
#include "port.h"
#include <stdint.h>

typedef enum {
    TERRAIN_FLAT,
    TERRAIN_UPHILL,
    TERRAIN_DOWNHILL,
    TERRAIN_ROUGH,
    TERRAIN_STAIRS
} TerrainType;

typedef struct {
    int step_count;
    float cadence;
    float balance;
    float gait_phase;
    int terrain_type;
} WalkingState;

void walking_init(void* state);
void walking_run(void* state);
void walking_cleanup(void* state);

void walking_step(WalkingState* ws);
float walking_get_cadence(WalkingState* ws);
float walking_get_balance(WalkingState* ws);

/* Binary MSG_NOTIFY payload for walking_handle_message. */
typedef struct {
    int32_t step_count;  /* >= 0 */
    float cadence;       /* finite, >= 0 */
    float balance;       /* finite, 0..1 */
    float gait_phase;    /* finite, 0..1 */
    int32_t terrain_type; /* TERRAIN_FLAT..TERRAIN_STAIRS */
} WalkingReportMsg;

/* Real handler (dummy-handler tranche 6): MSG_NOTIFY with an exact
 * WalkingReportMsg records the producer-reported gait state
 * exactly. walking_run no longer fabricates gait/balance/cadence
 * drift, and walking_step counts a step without inventing cadence
 * or balance. Any other type/size or out-of-range field is
 * rejected (-1) with state untouched. */
int walking_handle_message(const Message* msg);

WalkingState* walking_module_state(void);
Module* walking_module(void);

#endif
