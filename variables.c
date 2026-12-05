#include "variables.h"
#include <string.h>

static VariablesState state = {0};

void variables_init(void* state_ptr) {
    VariablesState* vs = (VariablesState*)state_ptr;
    if (!vs) return;
    memset(vs, 0, sizeof(VariablesState));
}

void variables_run(void* state_ptr) {
    VariablesState* vs = (VariablesState*)state_ptr;
    if (!vs) return;
    vs->mutable_count = 0;
    for (int i = 0; i < vs->variable_count; i++) {
        if (vs->entries[i].mutable_flag) vs->mutable_count++;
    }
}

void variables_cleanup(void* state_ptr) {
    (void)state_ptr;
}

int variables_add(VariablesState* vs, const VariableDescriptor* descriptor) {
    if (!vs || !descriptor || vs->variable_count >= VARIABLES_MAX) return -1;
    for (int i = 0; i < vs->variable_count; i++) {
        if (strcmp(vs->entries[i].name, descriptor->name) == 0) {
            vs->entries[i] = *descriptor;
            return i;
        }
    }
    vs->entries[vs->variable_count] = *descriptor;
    return vs->variable_count++;
}

const VariableDescriptor* variables_find(VariablesState* vs, const char* name) {
    if (!vs || !name) return NULL;
    for (int i = 0; i < vs->variable_count; i++) {
        if (strcmp(vs->entries[i].name, name) == 0) return &vs->entries[i];
    }
    return NULL;
}

int variables_set_value(VariablesState* vs, const char* name, const char* value) {
    if (!vs || !name || !value) return -1;
    for (int i = 0; i < vs->variable_count; i++) {
        if (strcmp(vs->entries[i].name, name) == 0) {
            strncpy(vs->entries[i].value, value, sizeof(vs->entries[i].value) - 1);
            vs->entries[i].value[sizeof(vs->entries[i].value) - 1] = '\0';
            return 0;
        }
    }
    return -1;
}

int variables_count(VariablesState* vs) {
    return vs ? vs->variable_count : 0;
}

VariablesState* variables_module_state(void) {
    return &state;
}

Module* variables_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "variables", &state, variables_init, variables_run, variables_cleanup);
    }
    return &m;
}
