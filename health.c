/*
 * health.c — producer-reported health metrics only.
 *
 * Nothing here derives or invents a health score: unreported
 * metrics stay NAN, overall_health moves only when a producer
 * reports it, and ticking changes nothing. The former weighted
 * assessment (0.3/0.2/0.3/0.2), the 1.0 initial overall, and the
 * epoch-time "uptime" are removed.
 */
#include "health.h"
#include <math.h>
#include <string.h>

static HealthState state = {0};

void health_init(void* state_ptr) {
    HealthState* hs = (HealthState*)state_ptr;
    if (!hs) return;
    hs->overall_health = NAN;
    hs->cognitive_load = NAN;
    hs->memory_utilization = NAN;
    hs->learning_rate = NAN;
    hs->emotional_stability = NAN;
    hs->system_uptime = 0;
}

void health_run(void* state_ptr) {
    /* Metrics change only through producer reports. */
    (void)state_ptr;
}

void health_cleanup(void* state_ptr) {
    (void)state_ptr;
}

/* Field for a 0..1 metric name, or NULL if not one. */
static float* health_unit_field(HealthState* hs, const char* metric_name) {
    if (strcmp(metric_name, "overall_health") == 0) return &hs->overall_health;
    if (strcmp(metric_name, "cognitive_load") == 0) return &hs->cognitive_load;
    if (strcmp(metric_name, "memory_utilization") == 0) return &hs->memory_utilization;
    if (strcmp(metric_name, "learning_rate") == 0) return &hs->learning_rate;
    if (strcmp(metric_name, "emotional_stability") == 0) return &hs->emotional_stability;
    return NULL;
}

static int health_metric_valid(const char* metric_name, float value) {
    if (!metric_name || !isfinite(value)) return 0;
    if (strcmp(metric_name, "system_uptime") == 0) {
        /* Strict bound: (float)INT_MAX rounds up to 2^31. */
        return value >= 0.0f && value < 2147483648.0f &&
               value == (float)(int)value;
    }
    return (strcmp(metric_name, "overall_health") == 0 ||
            strcmp(metric_name, "cognitive_load") == 0 ||
            strcmp(metric_name, "memory_utilization") == 0 ||
            strcmp(metric_name, "learning_rate") == 0 ||
            strcmp(metric_name, "emotional_stability") == 0) &&
           value >= 0.0f && value <= 1.0f;
}

void health_update_metric(HealthState* hs, const char* metric_name, float value) {
    if (!hs || !health_metric_valid(metric_name, value)) return;
    if (strcmp(metric_name, "system_uptime") == 0) {
        hs->system_uptime = (int)value;
        return;
    }
    *health_unit_field(hs, metric_name) = value;
}

float health_get_metric(HealthState* hs, const char* metric_name) {
    if (!hs || !metric_name) return NAN;
    if (strcmp(metric_name, "system_uptime") == 0) {
        return (float)hs->system_uptime;
    }
    float* field = health_unit_field(hs, metric_name);
    return field ? *field : NAN;
}

void health_assess_overall(HealthState* hs) {
    /* No invented assessment: overall_health is producer evidence. */
    (void)hs;
}

/* Zero-padded fixed field: nonempty, NUL-terminated, all padding
 * after the terminator is zero. */
static int health_padded_field(const char* field, size_t size) {
    size_t len = 0;
    while (len < size && field[len] != '\0') len++;
    if (len == 0 || len == size) return 0;
    for (size_t i = len + 1; i < size; i++) {
        if (field[i] != '\0') return 0;
    }
    return 1;
}

int health_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(HealthMetricMsg)) {
        return -1;
    }
    HealthMetricMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    if (!health_padded_field(payload.name, sizeof(payload.name)) ||
        !health_metric_valid(payload.name, payload.value)) {
        return -1;
    }
    health_update_metric(&state, payload.name, payload.value);
    return health_get_metric(&state, payload.name) == payload.value
               ? 0 : -1;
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
