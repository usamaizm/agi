#include "vitals.h"
#include "kernel.h"
#include <math.h>
#include <stdio.h>

static VitalsState vitals_state = {0};

void vitals_init(void* state) {
    VitalsState* v = (VitalsState*)state;
    if (!v) return;
    /* No platform measurement provider exists yet; unknown is NaN, not a guess. */
    v->cpu_load = NAN;
    v->memory_usage = NAN;
    v->temperature = NAN;
    v->uptime_hours = 0.0f;
    v->error_count = 0;
    v->recovery_count = 0;
}

float vitals_get_health_score(VitalsState* v) {
    if (!v) return NAN;

    float sum = 0.0f;
    int measurements = 0;
    if (isfinite(v->cpu_load) && v->cpu_load >= 0.0f && v->cpu_load <= 1.0f) {
        sum += 1.0f - v->cpu_load;
        ++measurements;
    }
    if (isfinite(v->memory_usage) && v->memory_usage >= 0.0f && v->memory_usage <= 1.0f) {
        sum += 1.0f - v->memory_usage;
        ++measurements;
    }
    if (isfinite(v->temperature) && v->temperature >= 0.0f && v->temperature <= 1.0f) {
        sum += 1.0f - v->temperature;
        ++measurements;
    }
    return measurements ? sum / (float)measurements : NAN;
}

void vitals_run(void* state) {
    VitalsState* v = (VitalsState*)state;
    if (!v) return;

    const KernelStats* stats = kernel_get_stats();
    if (stats) {
        v->uptime_hours = (float)stats->uptime_ms / 3600000.0f;
    }
    /* CPU, resident memory, and temperature remain unavailable until measured. */
}

void vitals_cleanup(void* state) {
    VitalsState* v = (VitalsState*)state;
    if (v) {
        float health = vitals_get_health_score(v);
        if (isfinite(health)) {
            printf("[Vitals] Uptime: %.2f hours, measured health: %.2f\n",
                   v->uptime_hours, health);
        } else {
            printf("[Vitals] Uptime: %.2f hours, health: unavailable (no measurements)\n",
                   v->uptime_hours);
        }
        printf("[Vitals] Errors: %d, Recoveries: %d\n", 
               v->error_count, v->recovery_count);
    }
}

VitalsState* vitals_module_state(void) {
    return &vitals_state;
}

Module* vitals_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "vitals", &vitals_state, vitals_init, vitals_run, vitals_cleanup);
    }
    return &m;
}