#include "metric.h"
#include "context.h"
#include <string.h>
#include <stdlib.h>

static MetricState state = {0};

void metric_init(void* state_ptr) {
    MetricState* ms = (MetricState*)state_ptr;
    if (!ms) return;
    memset(ms, 0, sizeof(MetricState));
}

void metric_run(void* state_ptr) {
    MetricState* ms = (MetricState*)state_ptr;
    SystemContext* ctx = agi_context();
    if (!ms || !ctx) return;
    if (ms->initialized && ms->current.weight > 0.0f) {
        emit_action(ctx, ACTION_REWARD, ms->current.value * ms->current.weight * 0.01f, 0);
    }
}

void metric_cleanup(void* state_ptr) {
    (void)state_ptr;
}

void metric_define(MetricState* ms, const char* name, float value, float weight) {
    if (!ms || !name) return;
    strncpy(ms->current.name, name, sizeof(ms->current.name) - 1);
    ms->current.name[sizeof(ms->current.name) - 1] = '\0';
    ms->current.value = value;
    ms->current.weight = weight;
    ms->initialized = 1;
}

const MetricDescriptor* metric_descriptor(MetricState* ms) {
    if (!ms || !ms->initialized) return NULL;
    return &ms->current;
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

