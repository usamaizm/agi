#ifndef FUNCTION_H
#define FUNCTION_H

#include "module.h"

#define FUNCTION_NAME_MAX 64
#define FUNCTION_SIGNATURE_MAX 128

typedef struct {
    char name[FUNCTION_NAME_MAX];
    char signature[FUNCTION_SIGNATURE_MAX];
    char module_name[32];
    int parameter_count;
    int risk_level;
    int callable;
} FunctionDescriptor;

typedef struct {
    FunctionDescriptor current;
    int initialized;
} FunctionState;

void function_init(void* state);
void function_run(void* state);
void function_cleanup(void* state);

void function_define(FunctionState* fs, const char* name, const char* signature, const char* module_name, int parameter_count);
void function_set_risk(FunctionState* fs, int risk_level);
void function_set_callable(FunctionState* fs, int callable);
const FunctionDescriptor* function_descriptor(FunctionState* fs);

FunctionState* function_module_state(void);
Module* function_module(void);

#endif
