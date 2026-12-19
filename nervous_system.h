#ifndef NERVOUS_SYSTEM_H
#define NERVOUS_SYSTEM_H

/*
 * nervous_system.h — the routing/channel table.
 *
 * Owns the channel table (source -> target, signal type, intensity).
 * Synapse fields (weight, reflex flag, STDP timestamps — see
 * synapse.h) live on NervousChannel so there is exactly one routing
 * table (evolution research §16.10). Design: docs/NERVOUS_SYSTEM.md.
 */

#include "module.h"
#include "port.h"
#include <stdint.h>

#define NERVOUS_SYSTEM_MAX_CHANNELS 128

typedef enum {
    NERVOUS_SIGNAL_UNKNOWN = 0,
    NERVOUS_SIGNAL_SENSORY,
    NERVOUS_SIGNAL_INTERNAL,
    NERVOUS_SIGNAL_MOTOR,
    NERVOUS_SIGNAL_FEEDBACK
} NervousSignalType;

typedef struct {
    char source[32];
    char target[32];
    NervousSignalType type;
    float intensity;
    int enabled;
    /* Synapse fields (synapse.h; evolution research §16.4). */
    float weight;          /* routing weight, signed; 1.0 = pass-through */
    int reflex;            /* 1 = bypass integration (safety interlock path) */
    int64_t last_pre_ms;      /* last presynaptic transmit (clock_now_ms scale) */
    int64_t last_post_ms;     /* last postsynaptic fire (clock_now_ms scale) */
    int stdp_enabled;      /* 0 = weight fixed by design/config (default) */
} NervousChannel;

typedef struct {
    NervousChannel channels[NERVOUS_SYSTEM_MAX_CHANNELS];
    int channel_count;
    int sensory_count;
    int motor_count;
    float last_signal_load;
} NervousSystemState;

void nervous_system_init(void* state);
void nervous_system_run(void* state);
void nervous_system_cleanup(void* state);

/* Appends exactly; a duplicate source/target pair, an
 * empty or over-long name, or an unknown signal type
 * rejects instead of truncating into a collision.
 * Sensory/motor counts and signal load stay exact. */
int nervous_system_add_channel(NervousSystemState* ns, const char* source, const char* target, NervousSignalType type);
/* Records exactly a finite 0..1 intensity; anything else
 * records nothing instead of clamping. */
int nervous_system_signal(NervousSystemState* ns, const char* source, const char* target, float intensity);
/* Exact sum of enabled intensities; -1 on NULL. */
float nervous_system_signal_load(NervousSystemState* ns);

/* Binary MSG_NOTIFY payload: appends the producer-reported
 * channel exactly. Names are zero-padded and non-empty;
 * type is a NervousSignalType, intensity finite 0..1,
 * enabled/reflex/stdp_enabled exactly 0 or 1, weight
 * finite, stamps non-negative. A duplicate pair rejects;
 * nothing signals by message and STDP enablement is a
 * producer assertion only. */
typedef struct {
    char source[32];
    char target[32];
    int32_t type;
    float intensity;
    int32_t enabled;
    float weight;
    int32_t reflex;
    int64_t last_pre_ms;
    int64_t last_post_ms;
    int32_t stdp_enabled;
} NervousSystemReportMsg;

/* Real handler (dummy-handler tranche 39): MSG_NOTIFY
 * NervousSystemReportMsg appends the producer-reported
 * channel exactly. Unknown types and malformed payloads
 * reject (-1) with state untouched. */
int nervous_system_handle_message(const Message* msg);

NervousSystemState* nervous_system_module_state(void);
Module* nervous_system_module(void);

#endif
