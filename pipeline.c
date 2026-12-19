/*
 * pipeline.c — declared pipelines, exact. Stage lists are
 * recorded verbatim; ticking executes nothing, and execution
 * is refused until a real stage executor exists — throughput
 * is never invented.
 */
#include "pipeline.h"
#include <stdio.h>
#include <string.h>

static PipelineState pipeline_state = {0};

static int pipeline_record(PipelineState* p, const int* modules, int count) {
    if (!p || !modules || count <= 0 || count > MAX_PIPELINE_STAGES ||
        p->pipeline_count >= MAX_PIPELINES) {
        return -1;
    }
    for (int i = 0; i < count; i++) {
        if (modules[i] < 0) return -1;
    }
    Pipeline* pl = &p->pipelines[p->pipeline_count];
    memset(pl, 0, sizeof(*pl));
    memcpy(pl->stage_modules, modules, (size_t)count * sizeof(int));
    pl->stage_count = count;
    pl->active = 1;
    p->pipeline_count++;
    return p->pipeline_count - 1;
}

void pipeline_init(void* state) {
    PipelineState* p = (PipelineState*)state;
    if (!p) return;
    memset(p, 0, sizeof(*p));
    /* Seeded declared topology; nothing has executed. */
    int learn_pipeline[] = {2, 5, 9};
    pipeline_record(p, learn_pipeline, 3);
    int reason_pipeline[] = {3, 4};
    pipeline_record(p, reason_pipeline, 2);
    int perceive_pipeline[] = {6, 7, 2};
    pipeline_record(p, perceive_pipeline, 3);
}

void pipeline_create(PipelineState* p, const int* modules, int count) {
    (void)pipeline_record(p, modules, count);
}

int pipeline_execute(PipelineState* p, int pipeline_id) {
    if (!p || pipeline_id < 0 || pipeline_id >= p->pipeline_count) {
        return -1;
    }
    /* No stage executor is registered; refuse rather than claim
       an execution with invented throughput. */
    return -1;
}

void pipeline_run(void* state) {
    /* Pipelines never execute on a tick. */
    (void)state;
}

void pipeline_cleanup(void* state) {
    PipelineState* p = (PipelineState*)state;
    if (p) {
        printf("[Pipeline] Pipelines: %d, Active: %d\n",
               p->pipeline_count, p->active_pipeline);
    }
}

int pipeline_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(PipelineCreateMsg)) {
        return -1;
    }
    PipelineCreateMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    if (payload.stage_count <= 0 ||
        payload.stage_count > MAX_PIPELINE_STAGES) {
        return -1;
    }
    for (int i = payload.stage_count; i < MAX_PIPELINE_STAGES; i++) {
        if (payload.stage_modules[i] != 0) return -1;
    }
    return pipeline_record(&pipeline_state, payload.stage_modules,
                           payload.stage_count) >= 0 ? 0 : -1;
}

PipelineState* pipeline_module_state(void) {
    return &pipeline_state;
}

Module* pipeline_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "pipeline", &pipeline_state,
                      pipeline_init, pipeline_run, pipeline_cleanup);
    }
    return &m;
}
