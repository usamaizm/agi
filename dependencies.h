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

/* Appends exactly: an invalid descriptor, a duplicate
 * source/target pair, and a full table reject (-1)
 * instead of silently replacing an entry;
 * unsatisfied_count is exact on append. */
int dependencies_add(DependenciesState* ds, const DependencyDescriptor* descriptor);
/* Exactly 0/1 on a recorded dependency; an unknown pair
 * or a non-0/1 flag rejects (-1), never coerced, and
 * unsatisfied_count stays exact. */
int dependencies_set_satisfied(DependenciesState* ds, const char* source, const char* target, int satisfied);
int dependencies_count(DependenciesState* ds);

/* Real handler (dummy-handler tranche 23): MSG_NOTIFY
 * DependencyReportMsg appends the producer-reported
 * descriptor exactly. Unknown types and malformed
 * payloads reject (-1) with state untouched. */
int dependencies_handle_message(const Message* msg);

DependenciesState* dependencies_module_state(void);
Module* dependencies_module(void);

#endif
