#ifndef METRIC_H
#define METRIC_H

#include "module.h"

typedef struct {
    char name[64];
    float value;
    float weight;
} MetricDescriptor;

typedef struct {
    MetricDescriptor current;
    int initialized;
} MetricState;

void metric_init(void* state);
void metric_run(void* state);
void metric_cleanup(void* state);

void metric_define(MetricState* ms, const char* name, float value, float weight);
const MetricDescriptor* metric_descriptor(MetricState* ms);

MetricState* metric_module_state(void);
Module* metric_module(void);

#endif

