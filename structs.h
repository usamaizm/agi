#ifndef STRUCTS_H
#define STRUCTS_H

#include "struct.h"

#define STRUCTS_MAX 256

typedef struct {
    StructDescriptor entries[STRUCTS_MAX];
    int struct_count;
    int packed_count;
} StructsState;

void structs_init(void* state);
void structs_run(void* state);
void structs_cleanup(void* state);

int structs_add(StructsState* ss, const StructDescriptor* descriptor);
const StructDescriptor* structs_find(StructsState* ss, const char* name);
int structs_set_packed(StructsState* ss, const char* name, int packed);
int structs_count(StructsState* ss);

StructsState* structs_module_state(void);
Module* structs_module(void);

#endif
