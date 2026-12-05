#include "parameters.h"
#include <string.h>

static ParametersState state = {0};

void parameters_init(void* state_ptr) {
    ParametersState* ps = (ParametersState*)state_ptr;
    if (!ps) return;
    memset(ps, 0, sizeof(ParametersState));
}

void parameters_run(void* state_ptr) {
    ParametersState* ps = (ParametersState*)state_ptr;
    if (!ps) return;
    ps->required_count = 0;
    for (int i = 0; i < ps->parameter_count; i++) {
        if (ps->entries[i].required) ps->required_count++;
    }
}

void parameters_cleanup(void* state_ptr) {
    (void)state_ptr;
}

int parameters_add(ParametersState* ps, const ParameterDescriptor* descriptor) {
    if (!ps || !descriptor || ps->parameter_count >= PARAMETERS_MAX) return -1;
    ps->entries[ps->parameter_count] = *descriptor;
    return ps->parameter_count++;
}

const ParameterDescriptor* parameters_find(ParametersState* ps, const char* name) {
    if (!ps || !name) return NULL;
    for (int i = 0; i < ps->parameter_count; i++) {
        if (strcmp(ps->entries[i].name, name) == 0) return &ps->entries[i];
    }
    return NULL;
}

int parameters_count(ParametersState* ps) {
    return ps ? ps->parameter_count : 0;
}

ParametersState* parameters_module_state(void) {
    return &state;
}

Module* parameters_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "parameters", &state, parameters_init, parameters_run, parameters_cleanup);
    }
    return &m;
}
