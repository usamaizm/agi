#ifndef METRIC_H
#define METRIC_H

#include "module.h"
#include "port.h"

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

/* Record a producer-reported metric exactly. Empty or over-long
 * names, non-finite values, and non-finite or negative weights
 * leave state untouched. */
void metric_define(MetricState* ms, const char* name, float value, float weight);
const MetricDescriptor* metric_descriptor(MetricState* ms);

/* Binary MSG_NOTIFY payload for metric_handle_message and
 * metrics_handle_message. */
typedef struct {
    char name[64]; /* nonempty, zero-padded */
    float value;   /* finite, as reported */
    float weight;  /* finite, >= 0, as reported */
} MetricMsg;

/* Real handler (dummy-handler tranche 8): MSG_NOTIFY MetricMsg
 * records the descriptor exactly. Unknown types and malformed
 * payloads reject (-1) with state untouched. */
int metric_handle_message(const Message* msg);

MetricState* metric_module_state(void);
Module* metric_module(void);

#endif
