#ifndef SPIKE_POPULATION_H
#define SPIKE_POPULATION_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "neuron.h"

/*
 * Spike population + counted-work accounting (frontier slice 8).
 *
 * A bounded population layer over the existing LIF unit (neuron.h),
 * with delta (event) encoding for sensor-style input: a sample only
 * becomes an event when it moves at least a deadband from the last
 * emitted value, so a quiet signal costs encode checks, not wakeups.
 *
 * Everything counted here is an OPERATION: samples checked, events
 * emitted/suppressed, deliveries, handler wakeups (units integrated),
 * absorptions, firings. Nothing is energy. No watt, joule, or
 * efficiency figure exists in this slice and none may be derived
 * from these counters: energy is unmeasured until a hardware target
 * is chosen and measured on it. The counters exist so sparsity is a
 * number that can regress or improve per workload, not a design
 * claim.
 *
 * Infrastructure beside spatial_map/assembly, not a registered
 * module; no production caller yet, no event-encoded sensing path
 * wired, no neuromorphic hardware claim. All entry points fail
 * closed: invalid input is rejected with population state untouched
 * (the rejection itself is counted, exactly).
 */

#define SPIKE_POP_MAX_UNITS 256
#define SPIKE_POP_MAX_CHANNELS 64

typedef enum {
    SPIKE_OK = 0,
    SPIKE_ERR_INVALID = -1, /* null / non-finite / bad parameter */
    SPIKE_ERR_RANGE = -2,   /* unit or channel index out of range */
    SPIKE_ERR_FULL = -3     /* population/channel capacity reached */
} SpikeStatus;

/* Counted work. Every field is a count of operations performed.
 * Invariants (asserted in tests):
 *   samples_checked == events_emitted + events_suppressed
 *                      + samples_rejected
 *   events_delivered == units_woken
 *   units_woken == absorbed + fired
 *   events_offered == events_delivered + deliveries_rejected
 */
typedef struct {
    uint64_t samples_checked;     /* encode checks performed */
    uint64_t events_emitted;      /* samples that crossed deadband */
    uint64_t events_suppressed;   /* samples absorbed by deadband */
    uint64_t samples_rejected;    /* non-finite samples, fail-closed */
    uint64_t events_offered;      /* delivery attempts, valid or not */
    uint64_t events_delivered;    /* deliveries integrated by a unit */
    uint64_t deliveries_rejected; /* bad index / non-finite amplitude */
    uint64_t units_woken;         /* handler wakeups = integrations */
    uint64_t absorbed;            /* integrated without firing */
    uint64_t fired;               /* integrated and fired */
    uint64_t decay_ops;           /* explicit decay sweeps applied */
} SpikeWork;

typedef struct {
    LifNeuron units[SPIKE_POP_MAX_UNITS];
    size_t unit_count;
    /* Delta-encoder state per channel: last emitted value. */
    float channel_last[SPIKE_POP_MAX_CHANNELS];
    bool channel_primed[SPIKE_POP_MAX_CHANNELS];
    size_t channel_count;
    SpikeWork work;
} SpikePopulation;

/* Initialise an empty population. Zeroes all counters. */
void spike_pop_init(SpikePopulation *pop);

/* Add one LIF unit with explicit parameters (validated exactly as
 * neuron_reset validates: threshold finite > 0, decay finite >= 0,
 * refractory >= 0). On success *index_out (if non-null) receives the
 * unit index. Fail-closed: invalid parameters or a full population
 * change nothing. */
SpikeStatus spike_pop_add_unit(SpikePopulation *pop, float threshold,
                               float decay_per_ms, int64_t refractory_ms,
                               int64_t now_ms, size_t *index_out);

/* Register a delta-encoding channel. On success *index_out (if
 * non-null) receives the channel index. The channel is unprimed:
 * its first finite sample always emits (there is no last value to
 * be quiet against). */
SpikeStatus spike_pop_add_channel(SpikePopulation *pop, size_t *index_out);

/*
 * Delta-encode one conditioned sensor sample.
 *
 * deadband must be finite and > 0. If |value - last_emitted| >=
 * deadband (or the channel is unprimed), the sample emits: returns
 * SPIKE_OK with *emitted_out = true and *amplitude_out = the signed
 * delta in deadband units, (value - last) / deadband (for a priming
 * sample, amplitude is +1: presence, not magnitude). Otherwise the
 * sample is suppressed by the deadband: *emitted_out = false and
 * *amplitude_out = 0. Either way last_emitted only moves on emit, so
 * slow drift accumulates against the deadband instead of being
 * forgotten sample by sample.
 *
 * Non-finite value/deadband or a bad channel rejects fail-closed:
 * encoder state untouched, outputs untouched, rejection counted.
 * This is an encoder over already-conditioned values (perception
 * pipeline output); it performs no conditioning of its own.
 */
SpikeStatus spike_pop_encode(SpikePopulation *pop, size_t channel,
                             float value, float deadband,
                             bool *emitted_out, float *amplitude_out);

/*
 * Deliver one event amplitude to one unit: decay-then-integrate via
 * neuron_integrate, counted as one wakeup, then absorbed or fired.
 * *fired_out (if non-null) reports whether the unit fired.
 * Bad index or non-finite amplitude rejects fail-closed with unit
 * state untouched; the attempt and rejection are counted.
 */
SpikeStatus spike_pop_deliver(SpikePopulation *pop, size_t unit,
                              float amplitude, int64_t now_ms,
                              bool *fired_out);

/* Apply leak to every unit at now_ms; counts one decay op per unit
 * actually swept. Returns units swept, or 0 for a null population. */
size_t spike_pop_decay_all(SpikePopulation *pop, int64_t now_ms);

/* Snapshot of the counted work (zeroed for a null population). */
SpikeWork spike_pop_work(const SpikePopulation *pop);

/* Sparsity as firings per thousand wakeups (permille), integer
 * arithmetic, 0 when nothing has woken. A ratio of operations,
 * never an energy figure. */
uint32_t spike_pop_firing_permille(const SpikePopulation *pop);

/* Units that have fired at least once. */
size_t spike_pop_active_units(const SpikePopulation *pop);

/* Zero the counters only; units and encoder state are kept. */
void spike_pop_reset_work(SpikePopulation *pop);

#endif
