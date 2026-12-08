#ifndef INTEGER_H
#define INTEGER_H

#include "module.h"
#include <stdint.h>

typedef struct {
    int64_t value;
    int64_t min;
    int64_t max;
    int precision;
    int overflow_count;
    int flags;
} IntegerState;

void integer_init(void* state);
void integer_run(void* state);
void integer_cleanup(void* state);

void integer_set(IntegerState* is, int64_t val);
int64_t integer_get(IntegerState* is);
void integer_add(IntegerState* is, int64_t delta);
void integer_multiply(IntegerState* is, int64_t factor);

IntegerState* integer_module_state(void);
Module* integer_module(void);

#endif
