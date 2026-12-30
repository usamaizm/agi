#include "dependency.h"
#include "memory_safety.h"
#include <string.h>

static DependencyState state = {0};

/* Text NUL-terminated within the field, zero-padded past
 * the NUL; empty only where allow_empty. */
static int dependency_padded_field(const char* field, size_t size,
                                   int allow_empty) {
    size_t i = 0;
    while (i < size && field[i] != '\0') i++;
    if (i == size || (i == 0 && !allow_empty)) return 0;
    for (i++; i < size; i++) {
        if (field[i] != '\0') return 0;
    }
    return 1;
}

static int dependency_fits(const char* text, size_t size,
                           int allow_empty) {
    return text && (allow_empty || text[0] != '\0') &&
           strlen(text) < size;
}

void dependency_init(void* state_ptr) {
    DependencyState* ds = (DependencyState*)state_ptr;
    if (ds) memset(ds, 0, sizeof(*ds));
}

void dependency_run(void* state_ptr) {
    /* Ticking requires and satisfies nothing. */
    (void)state_ptr;
}

void dependency_cleanup(void* state_ptr) {
    DependencyState* ds = (DependencyState*)state_ptr;
    if (ds) memset(ds, 0, sizeof(*ds));
}

void dependency_define(DependencyState* ds, const char* source, const char* target, const char* reason) {
    if (!ds || !dependency_fits(source, sizeof(ds->current.source), 0) ||
        !dependency_fits(target, sizeof(ds->current.target), 0) ||
        !dependency_fits(reason, sizeof(ds->current.reason), 1)) {
        return;
    }
    memset(&ds->current, 0, sizeof(ds->current));
    safe_strcpy(ds->current.source, source, sizeof(ds->current.source));
    safe_strcpy(ds->current.target, target, sizeof(ds->current.target));
    safe_strcpy(ds->current.reason, reason, sizeof(ds->current.reason));
    ds->initialized = 1;
}

void dependency_set_required(DependencyState* ds, int required) {
    if (!ds || !ds->initialized ||
        (required != 0 && required != 1)) {
        return;
    }
    ds->current.required = required;
}

void dependency_set_satisfied(DependencyState* ds, int satisfied) {
    if (!ds || !ds->initialized ||
        (satisfied != 0 && satisfied != 1)) {
        return;
    }
    ds->current.satisfied = satisfied;
}

const DependencyDescriptor* dependency_descriptor(DependencyState* ds) {
    if (!ds || !ds->initialized) return NULL;
    return &ds->current;
}

int dependency_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(DependencyReportMsg)) {
        return -1;
    }
    DependencyReportMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    if (!dependency_padded_field(payload.source,
                                 sizeof(payload.source), 0) ||
        !dependency_padded_field(payload.target,
                                 sizeof(payload.target), 0) ||
        !dependency_padded_field(payload.reason,
                                 sizeof(payload.reason), 1) ||
        (payload.required != 0 && payload.required != 1) ||
        (payload.satisfied != 0 && payload.satisfied != 1)) {
        return -1;
    }
    memset(&state.current, 0, sizeof(state.current));
    safe_strcpy(state.current.source, payload.source, sizeof(state.current.source));
    safe_strcpy(state.current.target, payload.target, sizeof(state.current.target));
    safe_strcpy(state.current.reason, payload.reason, sizeof(state.current.reason));
    state.current.required = payload.required;
    state.current.satisfied = payload.satisfied;
    state.initialized = 1;
    return 0;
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
