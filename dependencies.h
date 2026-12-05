#ifndef DEPENDENCIES_H
#define DEPENDENCIES_H

#include "dependency.h"

#define DEPENDENCIES_MAX 512

typedef struct {
    DependencyDescriptor entries[DEPENDENCIES_MAX];
    int dependency_count;
    int unsatisfied_count;
} DependenciesState;

void dependencies_init(void* state);
void dependencies_run(void* state);
void dependencies_cleanup(void* state);

int dependencies_add(DependenciesState* ds, const DependencyDescriptor* descriptor);
int dependencies_set_satisfied(DependenciesState* ds, const char* source, const char* target, int satisfied);
int dependencies_count(DependenciesState* ds);

DependenciesState* dependencies_module_state(void);
Module* dependencies_module(void);

#endif
