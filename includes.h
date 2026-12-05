#ifndef INCLUDES_H
#define INCLUDES_H

#include "include.h"

#define INCLUDES_MAX 1024

typedef struct {
    IncludeDescriptor entries[INCLUDES_MAX];
    int include_count;
    int unresolved_count;
} IncludesState;

void includes_init(void* state);
void includes_run(void* state);
void includes_cleanup(void* state);

int includes_add(IncludesState* is, const IncludeDescriptor* descriptor);
int includes_count(IncludesState* is);

IncludesState* includes_module_state(void);
Module* includes_module(void);

#endif
