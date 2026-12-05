#ifndef OFFSET_H
#define OFFSET_H

#include "module.h"
#include <stddef.h>

#define OFFSETOF(t, member) offsetof(t, member)
#define CONTAINER_OF(ptr, type, member) ((type*)((char*)(ptr) - offsetof(type, member)))

typedef struct {
    int offset_count;
    size_t last_offset;
    size_t last_struct_size;
} OffsetState;

void offset_init(void* state);
void offset_run(void* state);
void offset_cleanup(void* state);

size_t offset_calc(OffsetState* os, size_t offset, const char* member);
size_t offset_get(OffsetState* os);
int offset_container_of_demo(OffsetState* os);

OffsetState* offset_module_state(void);
Module* offset_module(void);

#endif
