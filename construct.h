#ifndef CONSTRUCT_H
#define CONSTRUCT_H

#include "module.h"

typedef struct {
    int construction_count;
    int destruction_count;
    int active_objects;
    int last_constructed_id;
    char last_type[64];
} ConstructState;

void construct_init(void* state);
void construct_run(void* state);
void construct_cleanup(void* state);

int construct_create(ConstructState* cs, const char* type, int initial_value);
int construct_destroy(ConstructState* cs, int object_id);
int construct_active_count(ConstructState* cs);
const char* construct_last_type(ConstructState* cs);

ConstructState* construct_module_state(void);
Module* construct_module(void);

#endif
