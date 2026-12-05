#include "dependency.h"
#include <string.h>
#include "context.h"

static DependencyState state = {0};

void dependency_init(void* state_ptr) {
    DependencyState* ds = (DependencyState*)state_ptr;
    if (!ds) return;
    memset(ds, 0, sizeof(DependencyState));
}

void dependency_run(void* state_ptr) {
    DependencyState* ds = (DependencyState*)state_ptr;
    if (!ds) return;
    if (ds->initialized && ds->current.satisfied) {
        context_add_reward(0.2f, 0);
    }
}

void dependency_cleanup(void* state_ptr) {
    (void)state_ptr;
}

void dependency_define(DependencyState* ds, const char* source, const char* target, const char* reason) {
    if (!ds || !source || !target || !reason) return;
    strncpy(ds->current.source, source, sizeof(ds->current.source) - 1);
    ds->current.source[sizeof(ds->current.source) - 1] = '\0';
    strncpy(ds->current.target, target, sizeof(ds->current.target) - 1);
    ds->current.target[sizeof(ds->current.target) - 1] = '\0';
    strncpy(ds->current.reason, reason, sizeof(ds->current.reason) - 1);
    ds->current.reason[sizeof(ds->current.reason) - 1] = '\0';
    ds->current.required = 1;
    ds->initialized = 1;
}

void dependency_set_required(DependencyState* ds, int required) {
    if (!ds) return;
    ds->current.required = required ? 1 : 0;
}

void dependency_set_satisfied(DependencyState* ds, int satisfied) {
    if (!ds) return;
    ds->current.satisfied = satisfied ? 1 : 0;
}

const DependencyDescriptor* dependency_descriptor(DependencyState* ds) {
    if (!ds || !ds->initialized) return NULL;
    return &ds->current;
}

DependencyState* dependency_module_state(void) {
    return &state;
}

Module* dependency_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "dependency", &state, dependency_init, dependency_run, dependency_cleanup);
    }
    return &m;
}
