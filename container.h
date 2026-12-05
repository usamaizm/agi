#ifndef CONTAINER_H
#define CONTAINER_H

#include "module.h"
#include <stddef.h>

typedef struct {
    char name[32];
    void* data;
    size_t capacity;
    size_t count;
    size_t element_size;
    int is_dynamic;
} Container;

typedef struct {
    Container c;
    int container_count;
    int resize_count;
} ContainerState;

void container_init(void* state);
void container_run(void* state);
void container_cleanup(void* state);

int container_create(ContainerState* cs, const char* name, size_t element_size, size_t initial_capacity);
int container_destroy(ContainerState* cs);
void* container_get(ContainerState* cs, size_t index);
int container_set(ContainerState* cs, size_t index, const void* element);
int container_push(ContainerState* cs, const void* element);
int container_pop(ContainerState* cs, void* out);
int container_resize(ContainerState* cs, size_t new_capacity);
size_t container_count(ContainerState* cs);
const char* container_name(ContainerState* cs);

ContainerState* container_module_state(void);
Module* container_module(void);

#endif
