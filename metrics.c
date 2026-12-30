/*
 * metrics.c — producer-reported metrics, recorded exactly.
 * Duplicates reject; nothing is silently replaced.
 */
#include "metrics.h"
#include "memory_safety.h"
#include <math.h>
#include <string.h>

static MetricsState state = {0};

void metrics_init(void* state_ptr) {
    MetricsState* ms = (MetricsState*)state_ptr;
    if (!ms) return;
    memset(ms, 0, sizeof(MetricsState));
}

void metrics_run(void* state_ptr) {
    /* Metric collection is observational; a populated registry is not success. */
    (void)state_ptr;
}

void metrics_cleanup(void* state_ptr) {
    (void)state_ptr;
}

static int metrics_count_valid(const MetricsState* ms) {
    return ms && ms->metric_count >= 0 && ms->metric_count <= METRICS_MAX;
}

int metrics_add(MetricsState* ms, const MetricDescriptor* descriptor) {
    if (!metrics_count_valid(ms) || !descriptor ||
        ms->metric_count >= METRICS_MAX ||
        !descriptor->name[0] ||
        !memchr(descriptor->name, '\0', sizeof(descriptor->name)) ||
        !isfinite(descriptor->value) ||
        !isfinite(descriptor->weight) || descriptor->weight < 0.0f) {
        return -1;
    }
    for (int i = 0; i < ms->metric_count; i++) {
        if (strcmp(ms->entries[i].name, descriptor->name) == 0) {
            return -1; /* duplicate: never a silent replace */
        }
    }
    int index = ms->metric_count;
    memset(&ms->entries[index], 0, sizeof(ms->entries[index]));
    safe_strcpy(ms->entries[index].name, descriptor->name,
                sizeof(ms->entries[index].name));
    ms->entries[index].value = descriptor->value;
    ms->entries[index].weight = descriptor->weight;
    ms->metric_count++;
    return index;
}

const MetricDescriptor* metrics_find(MetricsState* ms, const char* name) {
    if (!metrics_count_valid(ms) || !name) return NULL;
    for (int i = 0; i < ms->metric_count; i++) {
        if (strcmp(ms->entries[i].name, name) == 0) return &ms->entries[i];
    }
    return NULL;
}

int metrics_count(MetricsState* ms) {
    return metrics_count_valid(ms) ? ms->metric_count : 0;
}

/* Zero-padded fixed field: nonempty, NUL-terminated, all padding
 * after the terminator is zero. */
static int metrics_padded_field(const char* field, size_t size) {
    size_t len = 0;
    while (len < size && field[len] != '\0') len++;
    if (len == 0 || len == size) return 0;
    for (size_t i = len + 1; i < size; i++) {
        if (field[i] != '\0') return 0;
    }
    return 1;
}

int metrics_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(MetricMsg)) {
        return -1;
    }
    MetricMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    if (!metrics_padded_field(payload.name, sizeof(payload.name)) ||
        !isfinite(payload.value) || !isfinite(payload.weight) ||
        payload.weight < 0.0f) {
        return -1;
    }
    MetricDescriptor descriptor;
    memset(&descriptor, 0, sizeof(descriptor));
    safe_strcpy(descriptor.name, payload.name, sizeof(descriptor.name));
    descriptor.value = payload.value;
    descriptor.weight = payload.weight;
    return metrics_add(&state, &descriptor) >= 0 ? 0 : -1;
}

MetricsState* metrics_module_state(void) {
    return &state;
}

Module* metrics_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "metrics", &state, metrics_init, metrics_run, metrics_cleanup);
    }
    return &m;
}
