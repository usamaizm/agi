#ifndef INVARIANTS_H
#define INVARIANTS_H

#include "invariant.h"

#define INVARIANTS_MAX 256

typedef struct {
    InvariantDescriptor entries[INVARIANTS_MAX];
    int invariant_count;
    int broken_count;
} InvariantsState;

void invariants_init(void* state);
void invariants_run(void* state);
void invariants_cleanup(void* state);

int invariants_add(InvariantsState* is, const InvariantDescriptor* descriptor);
int invariants_set_satisfied(InvariantsState* is, const char* name, int satisfied);
int invariants_count(InvariantsState* is);

InvariantsState* invariants_module_state(void);
Module* invariants_module(void);

#endif
