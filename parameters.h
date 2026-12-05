#ifndef PARAMETERS_H
#define PARAMETERS_H

#include "parameter.h"

#define PARAMETERS_MAX 512

typedef struct {
    ParameterDescriptor entries[PARAMETERS_MAX];
    int parameter_count;
    int required_count;
} ParametersState;

void parameters_init(void* state);
void parameters_run(void* state);
void parameters_cleanup(void* state);

int parameters_add(ParametersState* ps, const ParameterDescriptor* descriptor);
const ParameterDescriptor* parameters_find(ParametersState* ps, const char* name);
int parameters_count(ParametersState* ps);

ParametersState* parameters_module_state(void);
Module* parameters_module(void);

#endif
