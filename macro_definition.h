#ifndef MACRO_DEFINITION_H
#define MACRO_DEFINITION_H

#include "module.h"

#define MACRO_DEFINITION_NAME_MAX 96
#define MACRO_DEFINITION_VALUE_MAX 160

typedef struct {
    char name[MACRO_DEFINITION_NAME_MAX];
    char value[MACRO_DEFINITION_VALUE_MAX];
    int function_like;
    int parameter_count;
} MacroDefinitionDescriptor;

typedef struct {
    MacroDefinitionDescriptor current;
    int initialized;
} MacroDefinitionState;

void macro_definition_init(void* state);
void macro_definition_run(void* state);
void macro_definition_cleanup(void* state);

void macro_definition_define(MacroDefinitionState* md, const char* name, const char* value);
void macro_definition_set_function_like(MacroDefinitionState* md, int function_like, int parameter_count);
const MacroDefinitionDescriptor* macro_definition_descriptor(MacroDefinitionState* md);

MacroDefinitionState* macro_definition_module_state(void);
Module* macro_definition_module(void);

#endif
