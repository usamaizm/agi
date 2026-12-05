#include "dependencies.h"
#include <string.h>

static DependenciesState state = {0};

void dependencies_init(void* state_ptr) {
    DependenciesState* ds = (DependenciesState*)state_ptr;
    if (!ds) return;
    memset(ds, 0, sizeof(DependenciesState));
}

void dependencies_run(void* state_ptr) {
    DependenciesState* ds = (DependenciesState*)state_ptr;
    if (!ds) return;
    ds->unsatisfied_count = 0;
    for (int i = 0; i < ds->dependency_count; i++) {
        if (ds->entries[i].required && !ds->entries[i].satisfied) ds->unsatisfied_count++;
    }
}

void dependencies_cleanup(void* state_ptr) {
    (void)state_ptr;
}

int dependencies_add(DependenciesState* ds, const DependencyDescriptor* descriptor) {
    if (!ds || !descriptor || ds->dependency_count >= DEPENDENCIES_MAX) return -1;
    ds->entries[ds->dependency_count] = *descriptor;
    return ds->dependency_count++;
}

int dependencies_set_satisfied(DependenciesState* ds, const char* source, const char* target, int satisfied) {
    if (!ds || !source || !target) return -1;
    for (int i = 0; i < ds->dependency_count; i++) {
        if (strcmp(ds->entries[i].source, source) == 0 && strcmp(ds->entries[i].target, target) == 0) {
            ds->entries[i].satisfied = satisfied ? 1 : 0;
            return 0;
        }
    }
    return -1;
}

int dependencies_count(DependenciesState* ds) {
    return ds ? ds->dependency_count : 0;
}

DependenciesState* dependencies_module_state(void) {
    return &state;
}

Module* dependencies_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "dependencies", &state, dependencies_init, dependencies_run, dependencies_cleanup);
    }
    return &m;
}
