#ifndef VOID_POINTER_H
#define VOID_POINTER_H

#include "module.h"
#include <stddef.h>

#define VOID_PTR_ADD(ptr, offset) ((void*)((char*)(ptr) + (offset)))
#define VOID_PTR_DIFF(a, b) ((int)((char*)(a) - (char*)(b)))

typedef struct {
    char buffer[64];
    int writes;
    int reads;
    int last_offset;
} VoidPointerState;

void void_pointer_init(void* state);
void void_pointer_run(void* state);
void void_pointer_cleanup(void* state);

void* void_pointer_write(VoidPointerState* vps, int offset, int value);
int void_pointer_read(VoidPointerState* vps, int offset);
void* void_pointer_at(VoidPointerState* vps, int offset);

VoidPointerState* void_pointer_module_state(void);
Module* void_pointer_module(void);

#endif
