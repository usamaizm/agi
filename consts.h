#ifndef CONSTS_H
#define CONSTS_H

#include "module.h"

#define MAX_CONSTANTS 32
#define CONSTS_NAME_MAX 32

#define CONSTS_TYPE_INT 0
#define CONSTS_TYPE_FLOAT 1

typedef struct {
    char name[CONSTS_NAME_MAX];
    int type;
    union {
        int i;
        float f;
    } value;
} Constant;

typedef struct {
    Constant entries[MAX_CONSTANTS];
    int count;
} ConstsState;

void consts_init(void* state);
void consts_run(void* state);
void consts_cleanup(void* state);

void consts_define_int(ConstsState* cs, const char* name, int value);
void consts_define_float(ConstsState* cs, const char* name, float value);
int consts_get_int(ConstsState* cs, const char* name, int* out);
int consts_get_float(ConstsState* cs, const char* name, float* out);
void consts_list(ConstsState* cs);

ConstsState* consts_module_state(void);
Module* consts_module(void);

#endif
