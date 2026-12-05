#include "metrics.h"
#include "context.h"
#include <string.h>
#include <stdlib.h>

static MetricsState state = {0};

void metrics_init(void* state_ptr) {
    MetricsState* ms = (MetricsState*)state_ptr;
    if (!ms) return;
    memset(ms, 0, sizeof(MetricsState));
}

void metrics_run(void* state_ptr) {
    MetricsState* ms = (MetricsState*)state_ptr;
    SystemContext* ctx = agi_context();
    if (!ms || !ctx) return;
    if (ms->metric_count > 0 && rand() % 100 < 15) {
        emit_action(ctx, ACTION_REWARD, 0.02f, 0);
    }
}

void metrics_cleanup(void* state_ptr) {
    (void)state_ptr;
}

int metrics_add(MetricsState* ms, const MetricDescriptor* descriptor) {
    if (!ms || !descriptor || ms->metric_count >= METRICS_MAX) return -1;
    for (int i = 0; i < ms->metric_count; i++) {
        if (strcmp(ms->entries[i].name, descriptor->name) == 0) {
            ms->entries[i] = *descriptor;
            return i;
        }
    }
    ms->entries[ms->metric_count] = *descriptor;
    return ms->metric_count++;
}

const MetricDescriptor* metrics_find(MetricsState* ms, const char* name) {
    if (!ms || !name) return NULL;
    for (int i = 0; i < ms->metric_count; i++) {
        if (strcmp(ms->entries[i].name, name) == 0) return &ms->entries[i];
    }
    return NULL;
}

int metrics_count(MetricsState* ms) {
    return ms ? ms->metric_count : 0;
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

