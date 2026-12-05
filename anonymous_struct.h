#ifndef ANONYMOUS_STRUCT_H
#define ANONYMOUS_STRUCT_H

#include "module.h"

typedef union {
    int i;
    float f;
    unsigned char bytes[4];
} AnonymousValue;

typedef struct {
    AnonymousValue value;
    int last_field;
    int conversions;
} AnonymousStructState;

void anonymous_struct_init(void* state);
void anonymous_struct_run(void* state);
void anonymous_struct_cleanup(void* state);

void anonymous_struct_set_int(AnonymousStructState* ass, int i);
void anonymous_struct_set_float(AnonymousStructState* ass, float f);
int anonymous_struct_get_int(AnonymousStructState* ass);
float anonymous_struct_get_float(AnonymousStructState* ass);
int anonymous_struct_conversions(AnonymousStructState* ass);

AnonymousStructState* anonymous_struct_module_state(void);
Module* anonymous_struct_module(void);

#endif
