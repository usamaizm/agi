#include "parameter.h"
#include <string.h>
#include "context.h"

static ParameterState state = {0};

void parameter_init(void* state_ptr) {
    ParameterState* ps = (ParameterState*)state_ptr;
    if (!ps) return;
    memset(ps, 0, sizeof(ParameterState));
}

void parameter_run(void* state_ptr) {
    ParameterState* ps = (ParameterState*)state_ptr;
    if (!ps) return;
    if (ps->initialized && ps->current.name[0] != '\0') {
        context_add_reward(0.1f, 0);
    }
}

void parameter_cleanup(void* state_ptr) {
    (void)state_ptr;
}

void parameter_define(ParameterState* ps, const char* name, const char* type_name, int position) {
    if (!ps || !name || !type_name) return;
    strncpy(ps->current.name, name, sizeof(ps->current.name) - 1);
    ps->current.name[sizeof(ps->current.name) - 1] = '\0';
    strncpy(ps->current.type_name, type_name, sizeof(ps->current.type_name) - 1);
    ps->current.type_name[sizeof(ps->current.type_name) - 1] = '\0';
    ps->current.position = position;
    ps->current.required = 1;
    ps->initialized = 1;
}

void parameter_set_required(ParameterState* ps, int required) {
    if (!ps) return;
    ps->current.required = required ? 1 : 0;
}

const ParameterDescriptor* parameter_descriptor(ParameterState* ps) {
    if (!ps || !ps->initialized) return NULL;
    return &ps->current;
}

ParameterState* parameter_module_state(void) {
    return &state;
}

Module* parameter_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "parameter", &state, parameter_init, parameter_run, parameter_cleanup);
    }
    return &m;
}
