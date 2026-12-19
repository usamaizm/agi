#ifndef PIPELINE_H
#define PIPELINE_H

#include "module.h"
#include "port.h"
#include <time.h>

#define MAX_PIPELINE_STAGES 8
#define MAX_PIPELINES 4

typedef struct {
    int stage_modules[MAX_PIPELINE_STAGES];
    int stage_count;
    int active;
    float throughput;    /* 0: unmeasured, never invented */
} Pipeline;

typedef struct {
    Pipeline pipelines[MAX_PIPELINES];
    int pipeline_count;
    int active_pipeline;
    time_t last_execution; /* 0: nothing has executed */
} PipelineState;

void pipeline_init(void* state);
void pipeline_run(void* state);
void pipeline_cleanup(void* state);

/* Record one pipeline exactly. A stage count outside
 * 1..MAX_PIPELINE_STAGES, a negative stage module, or a full
 * table records nothing instead of truncating the stage list. */
void pipeline_create(PipelineState* p, const int* modules, int count);
/* No stage executor exists, so execution is refused (-1) with
 * state untouched rather than claimed with invented
 * throughput. */
int pipeline_execute(PipelineState* p, int pipeline_id);

/* Binary MSG_NOTIFY payload for pipeline_handle_message. */
typedef struct {
    int stage_modules[MAX_PIPELINE_STAGES]; /* >= 0; unused slots 0 */
    int stage_count;                        /* 1..MAX_PIPELINE_STAGES */
} PipelineCreateMsg;

/* Real handler (dummy-handler tranche 11): MSG_NOTIFY
 * PipelineCreateMsg records the pipeline exactly and executes
 * nothing. Unknown types and malformed payloads reject (-1)
 * with state untouched. */
int pipeline_handle_message(const Message* msg);

PipelineState* pipeline_module_state(void);
Module* pipeline_module(void);

#endif
