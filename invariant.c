#include "invariant.h"
#include <string.h>
#include "context.h"

static InvariantState state = {0};

void invariant_init(void* state_ptr) {
    InvariantState* is = (InvariantState*)state_ptr;
    if (!is) return;
    memset(is, 0, sizeof(InvariantState));
}

void invariant_run(void* state_ptr) {
    InvariantState* is = (InvariantState*)state_ptr;
    if (!is) return;
    if (is->initialized && is->current.satisfied) {
        context_add_reward(0.2f, 0);
    }
}

void invariant_cleanup(void* state_ptr) {
    (void)state_ptr;
}

void invariant_define(InvariantState* is, const char* name, const char* rule, int severity) {
    if (!is || !name || !rule) return;
    strncpy(is->current.name, name, sizeof(is->current.name) - 1);
    is->current.name[sizeof(is->current.name) - 1] = '\0';
    strncpy(is->current.rule, rule, sizeof(is->current.rule) - 1);
    is->current.rule[sizeof(is->current.rule) - 1] = '\0';
    is->current.severity = severity;
    is->current.satisfied = 1;
    is->initialized = 1;
}

void invariant_set_satisfied(InvariantState* is, int satisfied) {
    if (!is) return;
    is->current.satisfied = satisfied ? 1 : 0;
}

const InvariantDescriptor* invariant_descriptor(InvariantState* is) {
    if (!is || !is->initialized) return NULL;
    return &is->current;
}

InvariantState* invariant_module_state(void) {
    return &state;
}

Module* invariant_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "invariant", &state, invariant_init, invariant_run, invariant_cleanup);
    }
    return &m;
}
