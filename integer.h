#ifndef INTEGER_H
#define INTEGER_H

#include "module.h"

typedef struct {
    long value;
    long min;
    long max;
    int precision;
    int overflow_count;
    int flags;
} IntegerState;

void integer_init(void* state);
void integer_run(void* state);
void integer_cleanup(void* state);

void integer_set(IntegerState* is, long val);
long integer_get(IntegerState* is);
void integer_add(IntegerState* is, long delta);
void integer_multiply(IntegerState* is, long factor);

IntegerState* integer_module_state(void);
Module* integer_module(void);

#endif
