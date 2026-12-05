#ifndef FUNCTIONS_H
#define FUNCTIONS_H

#include "function.h"

#define FUNCTIONS_MAX 256

typedef struct {
    FunctionDescriptor entries[FUNCTIONS_MAX];
    int function_count;
    int callable_count;
} FunctionsState;

void functions_init(void* state);
void functions_run(void* state);
void functions_cleanup(void* state);

int functions_add(FunctionsState* fs, const FunctionDescriptor* descriptor);
const FunctionDescriptor* functions_find(FunctionsState* fs, const char* name);
int functions_set_callable(FunctionsState* fs, const char* name, int callable);
int functions_count(FunctionsState* fs);

FunctionsState* functions_module_state(void);
Module* functions_module(void);

#endif
