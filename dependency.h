#ifndef DEPENDENCY_H
#define DEPENDENCY_H

#include "module.h"

#define DEPENDENCY_NAME_MAX 64

typedef struct {
    char source[DEPENDENCY_NAME_MAX];
    char target[DEPENDENCY_NAME_MAX];
    char reason[96];
    int required;
    int satisfied;
} DependencyDescriptor;

typedef struct {
    DependencyDescriptor current;
    int initialized;
} DependencyState;

void dependency_init(void* state);
void dependency_run(void* state);
void dependency_cleanup(void* state);

void dependency_define(DependencyState* ds, const char* source, const char* target, const char* reason);
void dependency_set_required(DependencyState* ds, int required);
void dependency_set_satisfied(DependencyState* ds, int satisfied);
const DependencyDescriptor* dependency_descriptor(DependencyState* ds);

DependencyState* dependency_module_state(void);
Module* dependency_module(void);

#endif
