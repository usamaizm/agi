#ifndef INVARIANT_H
#define INVARIANT_H

#include "module.h"

#define INVARIANT_NAME_MAX 64
#define INVARIANT_RULE_MAX 160

typedef struct {
    char name[INVARIANT_NAME_MAX];
    char rule[INVARIANT_RULE_MAX];
    int severity;
    int satisfied;
} InvariantDescriptor;

typedef struct {
    InvariantDescriptor current;
    int initialized;
} InvariantState;

void invariant_init(void* state);
void invariant_run(void* state);
void invariant_cleanup(void* state);

void invariant_define(InvariantState* is, const char* name, const char* rule, int severity);
void invariant_set_satisfied(InvariantState* is, int satisfied);
const InvariantDescriptor* invariant_descriptor(InvariantState* is);

InvariantState* invariant_module_state(void);
Module* invariant_module(void);

#endif
