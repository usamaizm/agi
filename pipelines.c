/*
 * pipelines.c — named pipeline chains, exact. Chains are
 * recorded verbatim; ticking neither rotates nor executes, and
 * execution is refused until a real stage executor exists.
 */
#include "pipelines.h"
#include <stdio.h>
#include <string.h>
#include <time.h>

static PipelinesState pipelines_state = {0};

void pipelines_init(void* state) {
    PipelinesState* p = (PipelinesState*)state;
    if (!p) return;
    memset(p, 0, sizeof(*p));
    /* Seeded declared topology; nothing has executed. */
    int perceive_chain[] = {6, 7, 2, 5};
    pipelines_create(p, "perceive", perceive_chain, 4);
    int learn_chain[] = {2, 3, 9, 4};
    pipelines_create(p, "learn", learn_chain, 4);
    int act_chain[] = {1, 11, 22};
    pipelines_create(p, "act", act_chain, 3);
    int think_chain[] = {15, 16, 3, 17};
    pipelines_create(p, "think", think_chain, 4);
    int adapt_chain[] = {9, 2, 19, 20};
    pipelines_create(p, "adapt", adapt_chain, 4);
}

int pipelines_create(PipelinesState* p, const char* name,
                     const int* modules, int count) {
    if (!p || !name || !name[0] || strlen(name) >= 32 || !modules ||
        count <= 0 || count > MAX_STAGES_PER_PIPELINE ||
        p->chain_count >= MAX_PIPELINE_CHAINS) {
        return -1;
    }
    for (int i = 0; i < count; i++) {
        if (modules[i] < 0) return -1;
    }
    for (int i = 0; i < p->chain_count; i++) {
        if (strcmp(p->chains[i].name, name) == 0) return -1;
    }
    PipelineChain* chain = &p->chains[p->chain_count];
    memset(chain, 0, sizeof(*chain));
    memcpy(chain->name, name, strlen(name));
    memcpy(chain->modules, modules, (size_t)count * sizeof(int));
    chain->stage_count = count;
    p->chain_count++;
    return p->chain_count - 1;
}

int pipelines_execute(PipelinesState* p, const char* name) {
    if (!p || !name) return -1;
    for (int i = 0; i < p->chain_count; i++) {
        if (strcmp(p->chains[i].name, name) == 0) {
            /* No stage executor is registered; refuse rather than
               claim an execution with invented counts/throughput. */
            return -1;
        }
    }
    return -1;
}

int pipelines_rotate(PipelinesState* p) {
    if (!p || p->chain_count == 0 ||
        p->active_chain < 0 || p->active_chain >= p->chain_count) {
        return -1;
    }
    p->active_chain = (p->active_chain + 1) % p->chain_count;
    p->last_rotation = time(NULL);
    return p->active_chain;
}

void pipelines_run(void* state) {
    /* Chains neither rotate nor execute on a tick. */
    (void)state;
}

void pipelines_cleanup(void* state) {
    PipelinesState* p = (PipelinesState*)state;
    if (p) {
        const char* active = p->chain_count > 0 &&
                             p->active_chain >= 0 &&
                             p->active_chain < p->chain_count
                                 ? p->chains[p->active_chain].name
                                 : "(none)";
        printf("[Pipelines] Chains: %d, Active: %s\n",
               p->chain_count, active);
        for (int i = 0; i < p->chain_count; i++) {
            printf("  - %s: %d stages, %d executions\n",
                   p->chains[i].name, p->chains[i].stage_count,
                   p->chains[i].execution_count);
        }
    }
}

static int pipelines_padded_field(const char* field, size_t size) {
    size_t len = 0;
    while (len < size && field[len] != '\0') len++;
    if (len == 0 || len == size) return 0;
    for (size_t i = len + 1; i < size; i++) {
        if (field[i] != '\0') return 0;
    }
    return 1;
}

int pipelines_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(PipelinesCreateMsg)) {
        return -1;
    }
    PipelinesCreateMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    if (payload.stage_count <= 0 ||
        payload.stage_count > MAX_STAGES_PER_PIPELINE ||
        !pipelines_padded_field(payload.name, sizeof(payload.name))) {
        return -1;
    }
    for (int i = payload.stage_count; i < MAX_STAGES_PER_PIPELINE; i++) {
        if (payload.modules[i] != 0) return -1;
    }
    return pipelines_create(&pipelines_state, payload.name,
                            payload.modules,
                            payload.stage_count) >= 0 ? 0 : -1;
}

PipelinesState* pipelines_module_state(void) {
    return &pipelines_state;
}

Module* pipelines_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "pipelines", &pipelines_state,
                      pipelines_init, pipelines_run, pipelines_cleanup);
    }
    return &m;
}
