#ifndef SYNAPSE_H
#define SYNAPSE_H

/*
 * synapse.h — weighted, plastic connection.
 *
 * The connection object of docs/NERVOUS_SYSTEM.md and evolution
 * research §1.2/§16.4. Synapse fields live on nervous_system's
 * NervousChannel (weight, reflex flag, STDP timestamps) rather than
 * in a parallel table — one routing table (research §16.10). Synapse
 * is an alias for NervousChannel so the §16.4 signatures read as
 * designed.
 *
 * STDP ships DISABLED: synapse_stdp() is a no-op unless the channel's
 * stdp_enabled flag is set, and nothing sets it today. Plasticity
 * without a correctness signal is drift; it enables per-channel only
 * once the TD signal exists (research §13 step 7). Until then weights
 * are set by design/config, not plasticity.
 *
 * The STDP window/tau/amplitude constants below are design
 * parameters to measure against real message timing, not biological
 * constants imported by fiat (research §1.2).
 */

#include "module.h"
#include "port.h"
#include "nervous_system.h"

typedef NervousChannel Synapse;

#define SYNAPSE_W_MAX 4.0f
#define SYNAPSE_W_MIN (-4.0f)
#define SYNAPSE_STDP_WINDOW_MS 100L
#define SYNAPSE_STDP_TAU_MS 20.0f
#define SYNAPSE_STDP_A_PLUS 0.1f
#define SYNAPSE_STDP_A_MINUS 0.1f

typedef struct {
    long transmit_count;
    long stdp_updates;     /* applied updates (enabled channels only) */
    long run_count;
} SynapseState;

void synapse_init(void* state);
void synapse_run(void* state);
void synapse_cleanup(void* state);

NervousChannel* synapse_find(NervousSystemState* ns, const char* source, const char* target);
float synapse_transmit(Synapse* s, float pre_output);   /* weight * pre_output; stamps last_pre_ms */
void synapse_stdp(Synapse* s, int64_t pre_ms, int64_t post_ms);
void synapse_set_weight(Synapse* s, float weight);      /* clamped to [SYNAPSE_W_MIN, SYNAPSE_W_MAX] */
/* Records exactly 0 or 1; any other value records nothing. */
void synapse_set_stdp_enabled(Synapse* s, int enabled);
/* -1 on NULL instead of inventing a non-reflex channel. */
int synapse_is_reflex(const Synapse* s);

/* Binary MSG_NOTIFY payload: records the producer-reported
 * transmit/STDP/run totals exactly (all non-negative).
 * Nothing transmits and no weight changes by message;
 * STDP enablement is never asserted by message. */
typedef struct {
    int64_t transmit_count;
    int64_t stdp_updates;
    int64_t run_count;
} SynapseReportMsg;

/* Real handler (dummy-handler tranche 39): MSG_NOTIFY
 * SynapseReportMsg records the producer-reported totals
 * exactly. Unknown types and malformed payloads reject
 * (-1) with state untouched. */
int synapse_handle_message(const Message* msg);

SynapseState* synapse_module_state(void);
Module* synapse_module(void);

#endif
