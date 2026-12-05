#ifndef TYPE_H
#define TYPE_H

#include "module.h"
#include <stddef.h>

#define TYPE_NAME_MAX 64
#define TYPE_KIND_MAX 32

typedef struct {
    char name[TYPE_NAME_MAX];
    char kind[TYPE_KIND_MAX];
    size_t size_bytes;
    int pointer_depth;
    int is_const;
} TypeDescriptor;

typedef struct {
    TypeDescriptor current;
    int initialized;
} TypeState;

void type_init(void* state);
void type_run(void* state);
void type_cleanup(void* state);

void type_define(TypeState* ts, const char* name, const char* kind, size_t size_bytes);
void type_set_pointer_depth(TypeState* ts, int pointer_depth);
void type_set_const(TypeState* ts, int is_const);
const TypeDescriptor* type_descriptor(TypeState* ts);

TypeState* type_module_state(void);
Module* type_module(void);

#endif
