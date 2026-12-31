#ifndef HOMEOSTASIS_REGULATION_H
#define HOMEOSTASIS_REGULATION_H

/*
 * homeostasis_regulation.h — bounded regulation of named variables.
 *
 * A free being manages its own material limits: energy, temperature,
 * load, queue depth. This module keeps a bounded table of named
 * regulated variables, each with a setpoint, an acceptable band
 * [low, high], a proportional gain, and a hard per-step correction
 * cap. Observations are caller-measured values with caller-supplied
 * timestamps — the module fabricates no readings and reads no clock.
 *
 * Regulation is a bounded PI step: inside the band the correction is
 * exactly zero (deadband, no hunting); outside it, correction =
 * clamp(kp * error + ki * integral, -max_step, +max_step) with the
 * integral itself clamped (anti-windup) so a long excursion cannot
 * accumulate an unbounded kick. The correction is a recommendation
 * the caller applies to its own actuator; this module drives no
 * hardware and claims no device.
 *
 * Fail-closed throughout: unknown names, non-finite values, invalid
 * bands/gains, and backwards timestamps reject with state untouched.
 */

#include "module.h"
#include "port.h"
#include <stdint.h>

#define HOMEOSTASIS_REGULATION_MAX_VARIABLES 16
#define HOMEOSTASIS_REGULATION_NAME_MAX 32

typedef enum {
    HOMEOSTASIS_REGULATION_UNOBSERVED = 0,
    HOMEOSTASIS_REGULATION_IN_BAND,
    HOMEOSTASIS_REGULATION_LOW,
    HOMEOSTASIS_REGULATION_HIGH
} HomeostasisRegulationStatus;

typedef struct {
    char name[HOMEOSTASIS_REGULATION_NAME_MAX];
    int active;
    double setpoint;
    double low;
    double high;
    double proportional_gain;
    double integral_gain;
    double max_step;
    double integral_limit;
    double value;
    double integral;
    double correction;
    int64_t last_observed_ms;
    int64_t observations;
    HomeostasisRegulationStatus status;
} HomeostasisRegulationVariable;

typedef struct {
    HomeostasisRegulationVariable
        variables[HOMEOSTASIS_REGULATION_MAX_VARIABLES];
    int count;
    int in_band_count;
    int out_of_band_count;
    int unobserved_count;
    double worst_normalized_deviation;
    int64_t total_observations;
    int64_t rejected_observations;
} HomeostasisRegulationState;

void homeostasis_regulation_init(void* state);
void homeostasis_regulation_run(void* state);
void homeostasis_regulation_cleanup(void* state);

/* Configure (or reconfigure) one named variable. Requires finite
 * values, low <= setpoint <= high, low < high, gains >= 0 with at
 * least one positive, max_step > 0, integral_limit >= 0. Reconfiguring
 * resets value/integral/correction to unobserved. Returns 0 on
 * success, -1 on invalid input or a full table. */
int homeostasis_regulation_configure(HomeostasisRegulationState* state,
                                     const char* name, double setpoint,
                                     double low, double high,
                                     double proportional_gain,
                                     double integral_gain, double max_step,
                                     double integral_limit);

/* Record one measured value at now_ms and compute the bounded
 * correction. Timestamps must not go backwards for a variable.
 * Returns 0 and stores the correction, or -1 untouched. */
int homeostasis_regulation_observe(HomeostasisRegulationState* state,
                                   const char* name, double value,
                                   int64_t now_ms,
                                   double* correction_out);

/* Look up one variable; NULL when unknown/invalid. */
const HomeostasisRegulationVariable* homeostasis_regulation_find(
    const HomeostasisRegulationState* state, const char* name);

/* Age of the last observation in ms; -1 when unknown/unobserved or
 * when now_ms precedes the observation. */
int64_t homeostasis_regulation_age_ms(const HomeostasisRegulationState* state,
                                      const char* name, int64_t now_ms);

/* Binary MSG_NOTIFY command payload. CONFIGURE carries the full
 * regulation contract; OBSERVE carries one measured value. Remote-
 * origin and malformed payloads reject (-1) untouched. */
#define HOMEOSTASIS_REGULATION_MAGIC 0x484f4d45u /* "HOME" */
typedef enum {
    HOMEOSTASIS_REGULATION_OP_CONFIGURE = 1,
    HOMEOSTASIS_REGULATION_OP_OBSERVE = 2
} HomeostasisRegulationOp;

typedef struct {
    uint32_t magic;
    int32_t op;
    char name[HOMEOSTASIS_REGULATION_NAME_MAX];
    double setpoint;
    double low;
    double high;
    double proportional_gain;
    double integral_gain;
    double max_step;
    double integral_limit;
    double value;
    int64_t now_ms;
} HomeostasisRegulationCommandMsg;

int homeostasis_regulation_handle_message(const Message* msg);

HomeostasisRegulationState* homeostasis_regulation_module_state(void);
Module* homeostasis_regulation_module(void);

#endif
