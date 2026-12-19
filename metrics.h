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

/* Append a producer-reported metric. Duplicate names (never a
 * silent replace), a full table, and malformed descriptors
 * reject (-1) with state untouched. Returns the entry index. */
int metrics_add(MetricsState* ms, const MetricDescriptor* descriptor);
const MetricDescriptor* metrics_find(MetricsState* ms, const char* name);
int metrics_count(MetricsState* ms);

/* Real handler (dummy-handler tranche 8): MSG_NOTIFY MetricMsg
 * appends the reported metric exactly. Unknown types, malformed
 * payloads, duplicates, and a full table reject (-1) with state
 * untouched. */
int metrics_handle_message(const Message* msg);

MetricsState* metrics_module_state(void);
Module* metrics_module(void);

#endif
