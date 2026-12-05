#ifndef FIELD_H
#define FIELD_H

#include "module.h"
#include <stddef.h>

#define FIELD_NAME_MAX 64
#define FIELD_TYPE_MAX 64

typedef struct {
    char name[FIELD_NAME_MAX];
    char type_name[FIELD_TYPE_MAX];
    size_t offset_bytes;
    size_t size_bytes;
    int mutable_flag;
} FieldDescriptor;

typedef struct {
    FieldDescriptor current;
    int initialized;
} FieldState;

void field_init(void* state);
void field_run(void* state);
void field_cleanup(void* state);

void field_define(FieldState* fs, const char* name, const char* type_name, size_t offset_bytes, size_t size_bytes);
void field_set_mutable(FieldState* fs, int mutable_flag);
const FieldDescriptor* field_descriptor(FieldState* fs);

FieldState* field_module_state(void);
Module* field_module(void);

#endif
