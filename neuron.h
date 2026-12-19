#ifndef NEURON_H
#define NEURON_H

/*
 * neuron.h — leaky integrate-and-fire unit.
 *
 * The integrator from docs/NERVOUS_SYSTEM.md §3.2 and evolution
 * research §1.1/§3.1/§16.4: a membrane potential that leaks toward
 * zero, integrates weighted input through a Hill (ultrasensitive)
 * response, fires all-or-none at threshold, then resets and sits
 * refractory.
 *
 * LifNeuron is a value type: nervous_system / reactor instantiate one
 * per target module. The registered "neuron" module holds the
 * default parameters new integrators are created with; it is not a
 * global brain. Honest name for the mechanism: threshold-gated event
 * dispatch with decay (research §1.1).
 *
 * neuron_hill(x, K) is sign-preserving and scaled so an input of
 * exactly K contributes exactly K (one threshold unit); the response
 * saturates at 2K. With NEURON_HILL_N = 3: hill(K/2) = 0.222K,
 * hill(K) = K, hill(2K) = 1.778K. Sub-threshold inputs are strongly
 * attenuated — summation works, but K must be tuned to the typical
 * input scale. The Hill coefficient is a design parameter to
 * measure, not a constant of nature (research §3.1).
 */

#include "module.h"
#include "port.h"
#include <stdint.h>
#include <stdbool.h>

#define NEURON_HILL_N 3.0f

typedef struct {
    float potential;
    float threshold;
    float decay_per_ms;    /* exponential leak: potential *= exp(-decay * dt) */
    int64_t refractory_ms;
    int64_t last_fired_ms;    /* -1 = never fired */
    int64_t last_update_ms;   /* last decay/integrate timestamp (clock scale) */
    long firings;
    long absorbed;         /* inputs integrated without firing */
} LifNeuron;

typedef struct {
    float default_threshold;
    float default_decay_per_ms;
    int64_t default_refractory_ms;
    long run_count;
} NeuronState;

void neuron_init(void* state);
void neuron_run(void* state);
void neuron_cleanup(void* state);

void neuron_reset(LifNeuron* n, float threshold, float decay_per_ms, int64_t refractory_ms, int64_t now_ms);
float neuron_hill(float x, float K);
void neuron_decay(LifNeuron* n, int64_t now_ms);
bool neuron_integrate(LifNeuron* n, float input, int64_t now_ms);   /* true iff fired */
void neuron_defaults(LifNeuron* n, int64_t now_ms);                 /* reset with module defaults */

/* Binary MSG_NOTIFY payload: records the producer-reported
 * default parameters and run count exactly. Threshold must
 * be finite and positive, decay finite and non-negative,
 * refractory and run count non-negative; nothing integrates
 * or fires by message. */
typedef struct {
    float default_threshold;
    float default_decay_per_ms;
    int64_t default_refractory_ms;
    int64_t run_count;
} NeuronReportMsg;

/* Real handler (dummy-handler tranche 39): MSG_NOTIFY
 * NeuronReportMsg records the producer-reported totals
 * exactly. Unknown types and malformed payloads reject
 * (-1) with state untouched. */
int neuron_handle_message(const Message* msg);

NeuronState* neuron_module_state(void);
Module* neuron_module(void);

#endif
