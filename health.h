#ifndef HEALTH_H
#define HEALTH_H

#include "module.h"
#include "port.h"

/* Producer-reported health metrics only. Every float field starts
 * at NAN (unreported) and moves only when a producer reports that
 * exact metric; no overall score is derived or invented.
 * system_uptime is producer-reported seconds, 0 until reported. */
typedef struct {
    float overall_health;
    float cognitive_load;
    float memory_utilization;
    float learning_rate;
    float emotional_stability;
    int system_uptime;
} HealthState;

void health_init(void* state);
void health_run(void* state);
void health_cleanup(void* state);

/* Record one producer-reported metric. Known names:
 * overall_health, cognitive_load, memory_utilization,
 * learning_rate, emotional_stability (finite, 0..1) and
 * system_uptime (finite integral seconds, >= 0). Unknown names
 * and out-of-range values leave state untouched. */
void health_update_metric(HealthState* hs, const char* metric_name, float value);
/* NAN for unreported metrics and unknown names. */
float health_get_metric(HealthState* hs, const char* metric_name);
/* Retained for API compatibility; deliberately a no-op. Overall
 * health is producer evidence, never a weighted invention. */
void health_assess_overall(HealthState* hs);

/* Binary MSG_NOTIFY payload for health_handle_message. */
typedef struct {
    char name[32]; /* known metric name, zero-padded */
    float value;   /* finite; range depends on the metric */
} HealthMetricMsg;

/* Real handler (dummy-handler tranche 8): MSG_NOTIFY
 * HealthMetricMsg records the reported metric exactly. Unknown
 * types/names and malformed or out-of-range payloads reject (-1)
 * with state untouched; ticking moves nothing. */
int health_handle_message(const Message* msg);

HealthState* health_module_state(void);
Module* health_module(void);

#endif
