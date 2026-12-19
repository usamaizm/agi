#include "dependencies.h"
#include <string.h>

static DependenciesState state = {0};

/* Text NUL-terminated within the field, zero-padded past
 * the NUL; empty only where allow_empty. */
static int dependencies_field(const char* field, size_t size,
                              int allow_empty) {
    size_t i = 0;
    while (i < size && field[i] != '\0') i++;
    if (i == size || (i == 0 && !allow_empty)) return 0;
    for (i++; i < size; i++) {
        if (field[i] != '\0') return 0;
    }
    return 1;
}

static int dependencies_valid(const DependencyDescriptor* d) {
    return d &&
           dependencies_field(d->source, sizeof(d->source), 0) &&
           dependencies_field(d->target, sizeof(d->target), 0) &&
           dependencies_field(d->reason, sizeof(d->reason), 1) &&
           (d->required == 0 || d->required == 1) &&
           (d->satisfied == 0 || d->satisfied == 1);
}

static int dependencies_count_valid(const DependenciesState* ds) {
    return ds->dependency_count >= 0 &&
           ds->dependency_count <= DEPENDENCIES_MAX;
}

static int dependencies_unsatisfied(const DependencyDescriptor* d) {
    return d->required && !d->satisfied;
}

static void dependencies_recount(DependenciesState* ds) {
    ds->unsatisfied_count = 0;
    for (int i = 0; i < ds->dependency_count; i++) {
        if (dependencies_unsatisfied(&ds->entries[i])) {
            ds->unsatisfied_count++;
        }
    }
}

void dependencies_init(void* state_ptr) {
    DependenciesState* ds = (DependenciesState*)state_ptr;
    if (ds) memset(ds, 0, sizeof(*ds));
}

void dependencies_run(void* state_ptr) {
    /* The derived count is exact on append; ticking only
     * recomputes the same exact value and satisfies
     * nothing. */
    DependenciesState* ds = (DependenciesState*)state_ptr;
    if (ds && dependencies_count_valid(ds)) dependencies_recount(ds);
}

void dependencies_cleanup(void* state_ptr) {
    DependenciesState* ds = (DependenciesState*)state_ptr;
    if (ds) memset(ds, 0, sizeof(*ds));
}

int dependencies_add(DependenciesState* ds, const DependencyDescriptor* descriptor) {
    if (!ds || !dependencies_valid(descriptor) ||
        !dependencies_count_valid(ds) ||
        ds->dependency_count >= DEPENDENCIES_MAX) {
        return -1;
    }
    for (int i = 0; i < ds->dependency_count; i++) {
        if (strcmp(ds->entries[i].source, descriptor->source) == 0 &&
            strcmp(ds->entries[i].target, descriptor->target) == 0) {
            return -1;
        }
    }
    ds->entries[ds->dependency_count] = *descriptor;
    if (dependencies_unsatisfied(descriptor)) ds->unsatisfied_count++;
    return ds->dependency_count++;
}

int dependencies_set_satisfied(DependenciesState* ds, const char* source, const char* target, int satisfied) {
    if (!ds || !source || !target ||
        !dependencies_count_valid(ds) ||
        (satisfied != 0 && satisfied != 1)) {
        return -1;
    }
    for (int i = 0; i < ds->dependency_count; i++) {
        if (strcmp(ds->entries[i].source, source) == 0 &&
            strcmp(ds->entries[i].target, target) == 0) {
            int was = dependencies_unsatisfied(&ds->entries[i]);
            ds->entries[i].satisfied = satisfied;
            int now = dependencies_unsatisfied(&ds->entries[i]);
            ds->unsatisfied_count += now - was;
            return 0;
        }
    }
    return -1;
}

int dependencies_count(DependenciesState* ds) {
    return ds && dependencies_count_valid(ds) ? ds->dependency_count : 0;
}

int dependencies_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(DependencyReportMsg)) {
        return -1;
    }
    DependencyReportMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    DependencyDescriptor descriptor;
    memset(&descriptor, 0, sizeof(descriptor));
    memcpy(descriptor.source, payload.source, sizeof(descriptor.source));
    memcpy(descriptor.target, payload.target, sizeof(descriptor.target));
    memcpy(descriptor.reason, payload.reason, sizeof(descriptor.reason));
    descriptor.required = payload.required;
    descriptor.satisfied = payload.satisfied;
    return dependencies_add(&state, &descriptor) < 0 ? -1 : 0;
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
