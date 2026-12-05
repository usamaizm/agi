#ifndef PARAMETER_H
#define PARAMETER_H

#include "module.h"

#define PARAMETER_NAME_MAX 64
#define PARAMETER_TYPE_MAX 64

typedef struct {
    char name[PARAMETER_NAME_MAX];
    char type_name[PARAMETER_TYPE_MAX];
    int position;
    int required;
} ParameterDescriptor;

typedef struct {
    ParameterDescriptor current;
    int initialized;
} ParameterState;

void parameter_init(void* state);
void parameter_run(void* state);
void parameter_cleanup(void* state);

void parameter_define(ParameterState* ps, const char* name, const char* type_name, int position);
void parameter_set_required(ParameterState* ps, int required);
const ParameterDescriptor* parameter_descriptor(ParameterState* ps);

ParameterState* parameter_module_state(void);
Module* parameter_module(void);

#endif
