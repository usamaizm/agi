#include "container.h"
#include <string.h>
#include <stdlib.h>
#include <stdio.h>

void container_init(void* state) {
    ContainerState* cs = (ContainerState*)state;
    cs->c.data = NULL;
    cs->c.capacity = 0;
    cs->c.count = 0;
    cs->c.element_size = 0;
    cs->c.name[0] = '\0';
    cs->c.is_dynamic = 0;
    cs->container_count = 0;
    cs->resize_count = 0;
}

void container_run(void* state) {
    ContainerState* cs = (ContainerState*)state;
    printf("[container] '%s' count=%zu/%zu resizes=%d\n",
           cs->c.name, cs->c.count, cs->c.capacity, cs->resize_count);
}

void container_cleanup(void* state) {
    ContainerState* cs = (ContainerState*)state;
    if (cs->c.data) {
        free(cs->c.data);
        cs->c.data = NULL;
    }
    cs->c.capacity = 0;
    cs->c.count = 0;
}

int container_create(ContainerState* cs, const char* name, size_t element_size, size_t initial_capacity) {
    if (!cs || !name || element_size == 0) return -1;

    cs->c.data = calloc(initial_capacity, element_size);
    if (!cs->c.data) return -1;

    strncpy(cs->c.name, name, sizeof(cs->c.name) - 1);
    cs->c.name[sizeof(cs->c.name) - 1] = '\0';
    cs->c.capacity = initial_capacity;
    cs->c.count = 0;
    cs->c.element_size = element_size;
    cs->c.is_dynamic = 1;
    cs->container_count++;
    return 0;
}

int container_destroy(ContainerState* cs) {
    if (!cs) return -1;
    if (cs->c.data) free(cs->c.data);
    cs->c.data = NULL;
    cs->c.capacity = 0;
    cs->c.count = 0;
    return 0;
}

void* container_get(ContainerState* cs, size_t index) {
    if (!cs || !cs->c.data || index >= cs->c.count) return NULL;
    return (char*)cs->c.data + (index * cs->c.element_size);
}

int container_set(ContainerState* cs, size_t index, const void* element) {
    if (!cs || !cs->c.data || !element || index >= cs->c.count) return -1;
    memcpy((char*)cs->c.data + (index * cs->c.element_size), element, cs->c.element_size);
    return 0;
}

int container_push(ContainerState* cs, const void* element) {
    if (!cs || !element) return -1;

    if (cs->c.count >= cs->c.capacity) {
        size_t new_cap = cs->c.capacity == 0 ? 4 : cs->c.capacity * 2;
        void* new_data = realloc(cs->c.data, new_cap * cs->c.element_size);
        if (!new_data) return -1;
        cs->c.data = new_data;
        cs->c.capacity = new_cap;
        cs->resize_count++;
    }

    memcpy((char*)cs->c.data + (cs->c.count * cs->c.element_size), element, cs->c.element_size);
    cs->c.count++;
    return 0;
}

int container_pop(ContainerState* cs, void* out) {
    if (!cs || !cs->c.data || cs->c.count == 0 || !out) return -1;
    cs->c.count--;
    memcpy(out, (char*)cs->c.data + (cs->c.count * cs->c.element_size), cs->c.element_size);
    return 0;
}

int container_resize(ContainerState* cs, size_t new_capacity) {
    if (!cs || new_capacity == 0) return -1;
    void* new_data = realloc(cs->c.data, new_capacity * cs->c.element_size);
    if (!new_data) return -1;
    cs->c.data = new_data;
    cs->c.capacity = new_capacity;
    if (cs->c.count > new_capacity) cs->c.count = new_capacity;
    cs->resize_count++;
    return 0;
}

size_t container_count(ContainerState* cs) {
    return cs ? cs->c.count : 0;
}

const char* container_name(ContainerState* cs) {
    return cs ? cs->c.name : NULL;
}

static ContainerState state = {0};

ContainerState* container_module_state(void) {
    return &state;
}

Module* container_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "container", &state, container_init, container_run, container_cleanup);
    }
    return &m;
}
