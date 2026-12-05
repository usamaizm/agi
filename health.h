#ifndef HEALTH_H
#define HEALTH_H

#include "module.h"

typedef struct {
    float overall_health;
    float cognitive_load;
    float memory_utilization;
    float learning_rate;
    float emotional_stability;
    int system_uptime;
    int last_check_tick;
} HealthState;

void health_init(void* state);
void health_run(void* state);
void health_cleanup(void* state);

void health_update_metric(HealthState* hs, const char* metric_name, float value);
float health_get_metric(HealthState* hs, const char* metric_name);
void health_assess_overall(HealthState* hs);

HealthState* health_module_state(void);
Module* health_module(void);

#endif