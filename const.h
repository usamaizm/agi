#ifndef CONST_H
#define CONST_H

#include "module.h"

#define MAX_CONSTANTS 32
#define CONST_NAME_MAX 32

#define CONST_TYPE_INT 0
#define CONST_TYPE_FLOAT 1

typedef struct {
    char name[CONST_NAME_MAX];
    int type;
    union {
        int i;
        float f;
    } value;
} Constant;

typedef struct {
    Constant entries[MAX_CONSTANTS];
    int count;
} ConstState;

void const_init(void* state);
void const_run(void* state);
void const_cleanup(void* state);

void const_define_int(ConstState* cs, const char* name, int value);
void const_define_float(ConstState* cs, const char* name, float value);
int const_get_int(ConstState* cs, const char* name, int* out);
int const_get_float(ConstState* cs, const char* name, float* out);
void const_list(ConstState* cs);

ConstState* const_module_state(void);
Module* const_module(void);

#endif
