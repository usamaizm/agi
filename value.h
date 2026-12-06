#ifndef VALUE_H
#define VALUE_H

#include "module.h"

typedef union {
    int i;
    float f;
    unsigned char bytes[4];
} ValueData;

typedef struct {
    ValueData value;
    int last_field;
    int conversions;
} ValueState;

void value_init(void* state);
void value_run(void* state);
void value_cleanup(void* state);

void value_set_int(ValueState* ass, int i);
void value_set_float(ValueState* ass, float f);
int value_get_int(ValueState* ass);
float value_get_float(ValueState* ass);
int value_conversions(ValueState* ass);

ValueState* value_module_state(void);
Module* value_module(void);

#endif
