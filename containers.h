#ifndef CONTAINERS_H
#define CONTAINERS_H

#include "module.h"
#include "container.h"

#define MAX_CONTAINERS 16

typedef struct {
    Container containers[MAX_CONTAINERS];
    int count;
    int active_index;
} ContainersState;

void containers_init(void* state);
void containers_run(void* state);
void containers_cleanup(void* state);

int containers_add(ContainersState* cs, const char* name, size_t element_size, size_t initial_capacity);
Container* containers_get(ContainersState* cs, const char* name);
Container* containers_get_by_index(ContainersState* cs, int index);
int containers_remove(ContainersState* cs, const char* name);
int containers_count(ContainersState* cs);

ContainersState* containers_module_state(void);
Module* containers_module(void);

#endif
