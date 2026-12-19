#ifndef STAND_H
#define STAND_H

#include "module.h"
#include "port.h"

typedef struct {
    float stability;
    float posture_quality;
    float energy_cost;
    float stand_duration;
} StandState;

void stand_init(void* state);
void stand_run(void* state);
void stand_cleanup(void* state);

void stand_maintain(StandState* s);
float stand_get_stability(StandState* s);
void stand_shift_weight(StandState* s);

/* Binary MSG_NOTIFY payload for stand_handle_message. */
typedef struct {
    float stability;       /* finite, 0..1 */
    float posture_quality; /* finite, 0..1 */
    float energy_cost;     /* finite, >= 0 */
    float stand_duration;  /* finite, >= 0 */
} StandReportMsg;

/* Real handler (dummy-handler tranche 6): MSG_NOTIFY with an exact
 * StandReportMsg records the producer-reported stance exactly.
 * stand_run no longer fabricates duration/energy/stability drift,
 * and stand_maintain/stand_shift_weight no longer invent
 * stability or posture changes. Any other type/size or
 * out-of-range field is rejected (-1) with state untouched. */
int stand_handle_message(const Message* msg);

StandState* stand_module_state(void);
Module* stand_module(void);

#endif
