#ifndef MEMSET_H
#define MEMSET_H

#include "module.h"
#include <string.h>
#include <stddef.h>

typedef struct {
    int zero_count;
    size_t last_size;
    size_t bytes_zeroed;
} MemsetState;

void memset_init(void* state);
void memset_run(void* state);
void memset_cleanup(void* state);

void* memset_zero(void* ptr, size_t size);

#define memzero(s) memset((s), 0, sizeof(*(s)))
#define MAKE_ZERO(t) ((t){0})

MemsetState* memset_module_state(void);
Module* memset_module(void);

#endif
