#ifndef METRICS_H
#define METRICS_H

#include "metric.h"

#define METRICS_MAX 256

typedef struct {
    MetricDescriptor entries[METRICS_MAX];
    int metric_count;
} MetricsState;

void metrics_init(void* state);
void metrics_run(void* state);
void metrics_cleanup(void* state);

int metrics_add(MetricsState* ms, const MetricDescriptor* descriptor);
const MetricDescriptor* metrics_find(MetricsState* ms, const char* name);
int metrics_count(MetricsState* ms);

MetricsState* metrics_module_state(void);
Module* metrics_module(void);

#endif

