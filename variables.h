#ifndef VARIABLES_H
#define VARIABLES_H

#include "variable.h"

#define VARIABLES_MAX 256

typedef struct {
    VariableDescriptor entries[VARIABLES_MAX];
    int variable_count;
    int mutable_count;
} VariablesState;

void variables_init(void* state);
void variables_run(void* state);
void variables_cleanup(void* state);

int variables_add(VariablesState* vs, const VariableDescriptor* descriptor);
const VariableDescriptor* variables_find(VariablesState* vs, const char* name);
int variables_set_value(VariablesState* vs, const char* name, const char* value);
int variables_count(VariablesState* vs);

VariablesState* variables_module_state(void);
Module* variables_module(void);

#endif
