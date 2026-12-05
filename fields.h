#ifndef FIELDS_H
#define FIELDS_H

#include "field.h"

#define FIELDS_MAX 512

typedef struct {
    FieldDescriptor entries[FIELDS_MAX];
    int field_count;
    size_t total_size_bytes;
} FieldsState;

void fields_init(void* state);
void fields_run(void* state);
void fields_cleanup(void* state);

int fields_add(FieldsState* fs, const FieldDescriptor* descriptor);
const FieldDescriptor* fields_find(FieldsState* fs, const char* name);
int fields_count(FieldsState* fs);

FieldsState* fields_module_state(void);
Module* fields_module(void);

#endif
