#ifndef VARIABLE_H
#define VARIABLE_H

#include "module.h"

#define VARIABLE_NAME_MAX 64
#define VARIABLE_TYPE_MAX 48
#define VARIABLE_VALUE_MAX 128

typedef struct {
    char name[VARIABLE_NAME_MAX];
    char type[VARIABLE_TYPE_MAX];
    char value[VARIABLE_VALUE_MAX];
    char scope[32];
    int mutable_flag;
    int initialized;
} VariableDescriptor;

typedef struct {
    VariableDescriptor current;
} VariableState;

void variable_init(void* state);
void variable_run(void* state);
void variable_cleanup(void* state);

void variable_define(VariableState* vs, const char* name, const char* type, const char* scope, int mutable_flag);
void variable_set_value(VariableState* vs, const char* value);
const VariableDescriptor* variable_descriptor(VariableState* vs);

VariableState* variable_module_state(void);
Module* variable_module(void);

#endif
