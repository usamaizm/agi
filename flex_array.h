#ifndef FLEX_ARRAY_H
#define FLEX_ARRAY_H

#include "module.h"
#include <stddef.h>

typedef struct {
    int count;
    int data[];
} FlexArrayInt;

typedef struct {
    int length;
    size_t total_size;
    int last_element;
    int creation_count;
} FlexArrayState;

void flex_array_init(void* state);
void flex_array_run(void* state);
void flex_array_cleanup(void* state);

FlexArrayInt* flex_array_create(int count);
int flex_array_get(FlexArrayInt* fa, int index);
int flex_array_free(FlexArrayInt* fa);
size_t flex_array_sizeof(int count);

FlexArrayState* flex_array_module_state(void);
Module* flex_array_module(void);

#endif
