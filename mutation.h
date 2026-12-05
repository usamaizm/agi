#ifndef MUTATION_H
#define MUTATION_H

#include "module.h"

#define MUTATION_TEXT_MAX 160

typedef struct {
    int id;
    char target[MUTATION_TEXT_MAX];
    char operation[48];
    char rationale[MUTATION_TEXT_MAX];
    float risk;
    int approved;
} MutationDescriptor;

typedef struct {
    MutationDescriptor current;
    int initialized;
} MutationState;

void mutation_init(void* state);
void mutation_run(void* state);
void mutation_cleanup(void* state);

void mutation_define(MutationState* ms, int id, const char* target, const char* operation, const char* rationale);
void mutation_set_risk(MutationState* ms, float risk);
void mutation_set_approved(MutationState* ms, int approved);
const MutationDescriptor* mutation_descriptor(MutationState* ms);

MutationState* mutation_module_state(void);
Module* mutation_module(void);

#endif
