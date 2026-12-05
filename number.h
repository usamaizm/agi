#ifndef NUMBER_H
#define NUMBER_H

#include "module.h"

typedef struct {
    int type;
    union {
        int i;
        float f;
    } value;
    char label[32];
    int convert_count;
} NumberState;

void number_init(void* state);
void number_run(void* state);
void number_cleanup(void* state);

void number_set_int(NumberState* ns, int val);
void number_set_float(NumberState* ns, float val);
int number_get_int(NumberState* ns);
float number_get_float(NumberState* ns);
int number_get_type(NumberState* ns);

NumberState* number_module_state(void);
Module* number_module(void);

#endif
