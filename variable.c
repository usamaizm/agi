#include "variable.h"
#include <string.h>
#include "context.h"

static VariableState state = {0};

void variable_init(void* state_ptr) {
    VariableState* vs = (VariableState*)state_ptr;
    if (!vs) return;
    memset(vs, 0, sizeof(VariableState));
}

void variable_run(void* state_ptr) {
    VariableState* vs = (VariableState*)state_ptr;
    if (!vs) return;
    if (vs->current.initialized && vs->current.value[0] != '\0') {
        context_add_reward(0.1f, 0);
    }
}

void variable_cleanup(void* state_ptr) {
    (void)state_ptr;
}

void variable_define(VariableState* vs, const char* name, const char* type, const char* scope, int mutable_flag) {
    if (!vs || !name || !type || !scope) return;
    strncpy(vs->current.name, name, sizeof(vs->current.name) - 1);
    vs->current.name[sizeof(vs->current.name) - 1] = '\0';
    strncpy(vs->current.type, type, sizeof(vs->current.type) - 1);
    vs->current.type[sizeof(vs->current.type) - 1] = '\0';
    strncpy(vs->current.scope, scope, sizeof(vs->current.scope) - 1);
    vs->current.scope[sizeof(vs->current.scope) - 1] = '\0';
    vs->current.mutable_flag = mutable_flag ? 1 : 0;
    vs->current.initialized = 1;
}

void variable_set_value(VariableState* vs, const char* value) {
    if (!vs || !value) return;
    strncpy(vs->current.value, value, sizeof(vs->current.value) - 1);
    vs->current.value[sizeof(vs->current.value) - 1] = '\0';
}

const VariableDescriptor* variable_descriptor(VariableState* vs) {
    if (!vs || !vs->current.initialized) return NULL;
    return &vs->current;
}

VariableState* variable_module_state(void) {
    return &state;
}

Module* variable_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "variable", &state, variable_init, variable_run, variable_cleanup);
    }
    return &m;
}
