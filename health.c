#include "health.h"
#include "module.h"
#include "context.h"
#include <string.h>
#include <stdio.h>
#include <time.h>

static HealthState state = {0};

void health_init(void* state_ptr) {
    HealthState* hs = (HealthState*)state_ptr;
    if (!hs) return;
    memset(hs, 0, sizeof(HealthState));
    hs->overall_health = 1.0f;
    hs->system_uptime = (int)time(NULL);
    hs->last_check_tick = 0;
    printf("[Health] Module initialized\n");
}

void health_run(void* state_ptr) {
    HealthState* hs = (HealthState*)state_ptr;
    SystemContext* ctx = agi_context();
    if (!hs || !ctx) return;
    
    // Update system uptime
    hs->system_uptime = (int)time(NULL);
    
    // Perform periodic health assessment every 100 ticks
    int current_tick = 0;
    if (ctx) {
        // In a real implementation, we'd get the tick from context
        // For now, we'll simulate it
        current_tick = hs->system_uptime % 1000;
    }
    
    if (current_tick - hs->last_check_tick >= 100) {
        health_assess_overall(hs);
        hs->last_check_tick = current_tick;
    }
}

void health_cleanup(void* state_ptr) {
    (void)state_ptr;
}

void health_update_metric(HealthState* hs, const char* metric_name, float value) {
    if (!hs || !metric_name) return;
    
    if (strcmp(metric_name, "cognitive_load") == 0) {
        hs->cognitive_load = value;
    } else if (strcmp(metric_name, "memory_utilization") == 0) {
        hs->memory_utilization = value;
    } else if (strcmp(metric_name, "learning_rate") == 0) {
        hs->learning_rate = value;
    } else if (strcmp(metric_name, "emotional_stability") == 0) {
        hs->emotional_stability = value;
    }
    
    // Reassess overall health when any metric updates
    health_assess_overall(hs);
}

float health_get_metric(HealthState* hs, const char* metric_name) {
    if (!hs || !metric_name) return 0.0f;
    
    if (strcmp(metric_name, "overall_health") == 0) {
        return hs->overall_health;
    } else if (strcmp(metric_name, "cognitive_load") == 0) {
        return hs->cognitive_load;
    } else if (strcmp(metric_name, "memory_utilization") == 0) {
        return hs->memory_utilization;
    } else if (strcmp(metric_name, "learning_rate") == 0) {
        return hs->learning_rate;
    } else if (strcmp(metric_name, "emotional_stability") == 0) {
        return hs->emotional_stability;
    }
    
    return 0.0f;
}

void health_assess_overall(HealthState* hs) {
    if (!hs) return;
    
    // Simple health assessment based on metrics
    // In a real system, this would be more sophisticated
    float cognitive_load_factor = 1.0f - hs->cognitive_load; // Lower is better
    float memory_factor = 1.0f - hs->memory_utilization;   // Lower is better
    float learning_factor = hs->learning_rate;               // Higher is better (up to a point)
    float emotional_factor = hs->emotional_stability;        // Higher is better
    
    // Clamp learning rate to reasonable range for health calculation
    if (learning_factor > 1.0f) learning_factor = 1.0f;
    
    // Weighted average of factors
    hs->overall_health = (cognitive_load_factor * 0.3f) + 
                         (memory_factor * 0.2f) + 
                         (learning_factor * 0.3f) + 
                         (emotional_factor * 0.2f);
                         
    // Clamp to valid range
    if (hs->overall_health < 0.0f) hs->overall_health = 0.0f;
    if (hs->overall_health > 1.0f) hs->overall_health = 1.0f;
}

HealthState* health_module_state(void) {
    return &state;
}

Module* health_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "health", &state, health_init, health_run, health_cleanup);
    }
    return &m;
}