#ifndef MUTATIONS_H
#define MUTATIONS_H

#include "mutation.h"

#define MUTATIONS_MAX 256

typedef struct {
    MutationDescriptor entries[MUTATIONS_MAX];
    int mutation_count;
    int approved_count;
    int next_id;
} MutationsState;

void mutations_init(void* state);
void mutations_run(void* state);
void mutations_cleanup(void* state);

int mutations_add(MutationsState* ms, const MutationDescriptor* descriptor);
int mutations_set_approved(MutationsState* ms, int id, int approved);
int mutations_count(MutationsState* ms);

MutationsState* mutations_module_state(void);
Module* mutations_module(void);

#endif
