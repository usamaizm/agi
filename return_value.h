#ifndef RETURN_VALUE_H
#define RETURN_VALUE_H

#include "module.h"

#define RETURN_VALUE_TYPE_MAX 64
#define RETURN_VALUE_MEANING_MAX 128

typedef struct {
    char type_name[RETURN_VALUE_TYPE_MAX];
    char meaning[RETURN_VALUE_MEANING_MAX];
    int nullable;
    int error_code;
} ReturnValueDescriptor;

typedef struct {
    ReturnValueDescriptor current;
    int initialized;
} ReturnValueState;

void return_value_init(void* state);
void return_value_run(void* state);
void return_value_cleanup(void* state);

void return_value_define(ReturnValueState* rs, const char* type_name, const char* meaning);
void return_value_set_nullable(ReturnValueState* rs, int nullable);
void return_value_set_error_code(ReturnValueState* rs, int error_code);
const ReturnValueDescriptor* return_value_descriptor(ReturnValueState* rs);

ReturnValueState* return_value_module_state(void);
Module* return_value_module(void);

#endif
