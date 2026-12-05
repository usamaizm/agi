#include "include.h"
#include <string.h>
#include "context.h"

static IncludeState state = {0};

void include_init(void* state_ptr) {
    IncludeState* is = (IncludeState*)state_ptr;
    if (!is) return;
    memset(is, 0, sizeof(IncludeState));
}

void include_run(void* state_ptr) {
    IncludeState* is = (IncludeState*)state_ptr;
    if (!is) return;
    if (is->initialized && is->current.resolved) {
        context_add_reward(0.1f, 0);
    }
}

void include_cleanup(void* state_ptr) {
    (void)state_ptr;
}

void include_define(IncludeState* is, const char* source_file, const char* included_file, int system_include) {
    if (!is || !source_file || !included_file) return;
    strncpy(is->current.source_file, source_file, sizeof(is->current.source_file) - 1);
    is->current.source_file[sizeof(is->current.source_file) - 1] = '\0';
    strncpy(is->current.included_file, included_file, sizeof(is->current.included_file) - 1);
    is->current.included_file[sizeof(is->current.included_file) - 1] = '\0';
    is->current.system_include = system_include ? 1 : 0;
    is->initialized = 1;
}

void include_set_resolved(IncludeState* is, int resolved) {
    if (!is) return;
    is->current.resolved = resolved ? 1 : 0;
}

const IncludeDescriptor* include_descriptor(IncludeState* is) {
    if (!is || !is->initialized) return NULL;
    return &is->current;
}

IncludeState* include_module_state(void) {
    return &state;
}

Module* include_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "include", &state, include_init, include_run, include_cleanup);
    }
    return &m;
}
