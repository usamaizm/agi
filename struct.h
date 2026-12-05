#ifndef STRUCT_H
#define STRUCT_H

#include "module.h"
#include <stddef.h>

#define STRUCT_NAME_MAX 64

typedef struct {
    char name[STRUCT_NAME_MAX];
    size_t size_bytes;
    int field_count;
    int packed;
} StructDescriptor;

typedef struct {
    StructDescriptor current;
    int initialized;
} StructState;

void struct_init(void* state);
void struct_run(void* state);
void struct_cleanup(void* state);

void struct_define(StructState* ss, const char* name, size_t size_bytes, int field_count);
void struct_set_packed(StructState* ss, int packed);
const StructDescriptor* struct_descriptor(StructState* ss);

StructState* struct_module_state(void);
Module* struct_module(void);

#endif
