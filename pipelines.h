#ifndef PIPELINES_H
#define PIPELINES_H

#include "module.h"
#include "port.h"
#include <time.h>

#define MAX_PIPELINE_CHAINS 8
#define MAX_STAGES_PER_PIPELINE 6

typedef struct {
    char name[32];
    int modules[MAX_STAGES_PER_PIPELINE];
    int stage_count;
    int current_stage;
    time_t last_execution; /* 0: nothing has executed */
    int execution_count;   /* exact; only a real executor moves it */
    float throughput;      /* 0: unmeasured, never invented */
} PipelineChain;

typedef struct {
    PipelineChain chains[MAX_PIPELINE_CHAINS];
    int chain_count;
    int active_chain;
    time_t last_rotation;  /* 0 until an explicit rotate */
} PipelinesState;

void pipelines_init(void* state);
void pipelines_run(void* state);
void pipelines_cleanup(void* state);

/* Record one named chain exactly; returns its index or -1.
 * Empty or over-long names, duplicates, a stage count outside
 * 1..MAX_STAGES_PER_PIPELINE, a negative stage module, or a
 * full table reject with state untouched. */
int pipelines_create(PipelinesState* p, const char* name, const int* modules, int count);
/* No stage executor exists, so execution is refused (-1) with
 * state untouched rather than claimed with invented counts,
 * stage advances, or throughput. */
int pipelines_execute(PipelinesState* p, const char* name);
/* Explicitly advance the active chain; returns its index or -1. */
int pipelines_rotate(PipelinesState* p);

/* Binary MSG_NOTIFY payload for pipelines_handle_message. */
typedef struct {
    char name[32];                          /* nonempty, zero-padded */
    int modules[MAX_STAGES_PER_PIPELINE];   /* >= 0; unused slots 0 */
    int stage_count;                        /* 1..MAX_STAGES_PER_PIPELINE */
} PipelinesCreateMsg;

/* Real handler (dummy-handler tranche 11): MSG_NOTIFY
 * PipelinesCreateMsg records the chain exactly and executes
 * nothing. Unknown types and malformed payloads reject (-1)
 * with state untouched. */
int pipelines_handle_message(const Message* msg);

PipelinesState* pipelines_module_state(void);
Module* pipelines_module(void);

#endif
