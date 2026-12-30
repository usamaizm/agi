/*
 * metric.c — one producer-reported metric, recorded exactly.
 * Non-finite values and negative weights are not evidence.
 */
#include "metric.h"
#include "memory_safety.h"
#include <math.h>
#include <string.h>

static MetricState state = {0};

void metric_init(void* state_ptr) {
    MetricState* ms = (MetricState*)state_ptr;
    if (!ms) return;
    memset(ms, 0, sizeof(MetricState));
}

void metric_run(void* state_ptr) {
    (void)state_ptr;
}

void metric_cleanup(void* state_ptr) {
    (void)state_ptr;
}

void metric_define(MetricState* ms, const char* name, float value, float weight) {
    if (!ms || !name || !name[0] ||
        strlen(name) >= sizeof(ms->current.name) ||
        !isfinite(value) || !isfinite(weight) || weight < 0.0f) {
        return;
    }
    memset(&ms->current, 0, sizeof(ms->current));
    safe_strcpy(ms->current.name, name, sizeof(ms->current.name));
    ms->current.value = value;
    ms->current.weight = weight;
    ms->initialized = 1;
}

const MetricDescriptor* metric_descriptor(MetricState* ms) {
    if (!ms || !ms->initialized) return NULL;
    return &ms->current;
}

/* Zero-padded fixed field: nonempty, NUL-terminated, all padding
 * after the terminator is zero. */
static int metric_padded_field(const char* field, size_t size) {
    size_t len = 0;
    while (len < size && field[len] != '\0') len++;
    if (len == 0 || len == size) return 0;
    for (size_t i = len + 1; i < size; i++) {
        if (field[i] != '\0') return 0;
    }
    return 1;
}

int metric_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(MetricMsg)) {
        return -1;
    }
    MetricMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    if (!metric_padded_field(payload.name, sizeof(payload.name)) ||
        !isfinite(payload.value) || !isfinite(payload.weight) ||
        payload.weight < 0.0f) {
        return -1;
    }
    metric_define(&state, payload.name, payload.value, payload.weight);
    const MetricDescriptor* current = metric_descriptor(&state);
    return current && strcmp(current->name, payload.name) == 0 &&
                   current->value == payload.value &&
                   current->weight == payload.weight
               ? 0 : -1;
}

MetricState* metric_module_state(void) {
    return &state;
}

Module* metric_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "metric", &state, metric_init, metric_run, metric_cleanup);
    }
    return &m;
}
