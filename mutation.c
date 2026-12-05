#include "mutation.h"
#include "module.h"
#include "context.h"
#include <string.h>
#include <stdio.h>
#include <time.h>

static MutationState state = {0};

void mutation_init(void* state_ptr) {
    MutationState* ms = (MutationState*)state_ptr;
    if (!ms) return;
    memset(ms, 0, sizeof(MutationState));
    printf("[Mutation] Module initialized\n");
}

void mutation_run(void* state_ptr) {
    MutationState* ms = (MutationState*)state_ptr;
    SystemContext* ctx = agi_context();
    if (!ms || !ctx) return;

    if (ms->initialized) {
        float risk_factor = ms->current.risk;
        if (ms->current.approved && risk_factor < 0.5f) {
            emit_action(ctx, ACTION_REWARD, 0.1f * (1.0f - risk_factor), 0);
        } else if (risk_factor > 0.8f) {
            emit_action(ctx, ACTION_PENALTY, 0.05f * risk_factor, 0);
        }
    }
}

void mutation_cleanup(void* state_ptr) {
    (void)state_ptr;
}

void mutation_define(MutationState* ms, int id, const char* target, const char* operation, const char* rationale) {
    if (!ms || !target || !operation || !rationale) return;
    ms->current.id = id;
    strncpy(ms->current.target, target, sizeof(ms->current.target) - 1);
    ms->current.target[sizeof(ms->current.target) - 1] = '\0';
    strncpy(ms->current.operation, operation, sizeof(ms->current.operation) - 1);
    ms->current.operation[sizeof(ms->current.operation) - 1] = '\0';
    strncpy(ms->current.rationale, rationale, sizeof(ms->current.rationale) - 1);
    ms->current.rationale[sizeof(ms->current.rationale) - 1] = '\0';
    ms->initialized = 1;
}

void mutation_set_risk(MutationState* ms, float risk) {
    if (!ms) return;
    ms->current.risk = risk;
}

void mutation_set_approved(MutationState* ms, int approved) {
    if (!ms) return;
    ms->current.approved = approved ? 1 : 0;
}

const MutationDescriptor* mutation_descriptor(MutationState* ms) {
    if (!ms || !ms->initialized) return NULL;
    return &ms->current;
}

MutationState* mutation_module_state(void) {
    return &state;
}

Module* mutation_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "mutation", &state, mutation_init, mutation_run, mutation_cleanup);
    }
    return &m;
}
