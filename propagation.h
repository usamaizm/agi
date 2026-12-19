#ifndef PROPAGATION_H
#define PROPAGATION_H

#include "module.h"
#include "port.h"
#include <stdint.h>

#define MAX_PROPAGATION_LAYERS 4

typedef struct {
    float layer_values[MAX_PROPAGATION_LAYERS];
    float signal_strength;
    float decay_rate;
    int propagation_enabled;
} PropagationState;

void propagation_init(void* state);
void propagation_run(void* state);
void propagation_cleanup(void* state);

/* Records a signal in finite 0..1 exactly as the strength
 * and first layer value; a value outside records nothing
 * instead of clamping. */
void propagation_signal(PropagationState* p, float strength);
/* Records exactly 0/1; any other value records nothing
 * instead of coercing to enabled. */
void propagation_enable(PropagationState* p, int enabled);

/* Binary MSG_NOTIFY payload: producer-reported totals,
 * recorded exactly; nothing propagates by message.
 * Layer values, strength, and decay are finite 0..1 and
 * enabled is exactly 0/1. */
typedef struct {
    float layer_values[MAX_PROPAGATION_LAYERS]; /* finite 0..1 */
    float signal_strength;                      /* finite 0..1 */
    float decay_rate;                           /* finite 0..1 */
    int32_t propagation_enabled;                /* exactly 0/1 */
} PropagationReportMsg;

/* Real handler (dummy-handler tranche 37): MSG_NOTIFY
 * PropagationReportMsg records the producer-reported
 * totals exactly. Unknown types and malformed payloads
 * reject (-1) with state untouched. */
int propagation_handle_message(const Message* msg);

PropagationState* propagation_module_state(void);
Module* propagation_module(void);

#endif
