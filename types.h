#ifndef TYPES_H
#define TYPES_H

#include "type.h"

#define TYPES_MAX 256

typedef struct {
    TypeDescriptor entries[TYPES_MAX];
    int type_count;
    int pointer_type_count;
} TypesState;

void types_init(void* state);
void types_run(void* state);
void types_cleanup(void* state);

int types_add(TypesState* ts, const TypeDescriptor* descriptor);
const TypeDescriptor* types_find(TypesState* ts, const char* name);
int types_count(TypesState* ts);

TypesState* types_module_state(void);
Module* types_module(void);

#endif
