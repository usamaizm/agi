#include "containers.h"
#include <string.h>
#include <stdlib.h>
#include <stdio.h>

void containers_init(void* state) {
    ContainersState* cs = (ContainersState*)state;
    cs->count = 0;
    cs->active_index = -1;
    for (int i = 0; i < MAX_CONTAINERS; i++) {
        cs->containers[i].data = NULL;
        cs->containers[i].capacity = 0;
        cs->containers[i].count = 0;
        cs->containers[i].element_size = 0;
        cs->containers[i].name[0] = '\0';
        cs->containers[i].is_dynamic = 0;
    }
}

void containers_run(void* state) {
    ContainersState* cs = (ContainersState*)state;
    printf("[containers] %d active containers\n", cs->count);
    for (int i = 0; i < cs->count; i++) {
        Container* c = &cs->containers[i];
        printf("  [%d] '%s' count=%zu/%zu\n", i, c->name, c->count, c->capacity);
    }
}

void containers_cleanup(void* state) {
    ContainersState* cs = (ContainersState*)state;
    for (int i = 0; i < cs->count; i++) {
        if (cs->containers[i].data) {
            free(cs->containers[i].data);
            cs->containers[i].data = NULL;
        }
    }
    cs->count = 0;
}

int containers_add(ContainersState* cs, const char* name, size_t element_size, size_t initial_capacity) {
    if (!cs || !name || cs->count >= MAX_CONTAINERS || element_size == 0) return -1;

    Container* c = &cs->containers[cs->count];
    c->data = calloc(initial_capacity, element_size);
    if (!c->data) return -1;

    strncpy(c->name, name, sizeof(c->name) - 1);
    c->name[sizeof(c->name) - 1] = '\0';
    c->capacity = initial_capacity;
    c->count = 0;
    c->element_size = element_size;
    c->is_dynamic = 1;
    cs->active_index = cs->count;
    cs->count++;
    return 0;
}

Container* containers_get(ContainersState* cs, const char* name) {
    if (!cs || !name) return NULL;
    for (int i = 0; i < cs->count; i++) {
        if (strcmp(cs->containers[i].name, name) == 0) {
            cs->active_index = i;
            return &cs->containers[i];
        }
    }
    return NULL;
}

Container* containers_get_by_index(ContainersState* cs, int index) {
    if (!cs || index < 0 || index >= cs->count) return NULL;
    cs->active_index = index;
    return &cs->containers[index];
}

int containers_remove(ContainersState* cs, const char* name) {
    if (!cs || !name) return -1;
    for (int i = 0; i < cs->count; i++) {
        if (strcmp(cs->containers[i].name, name) == 0) {
            if (cs->containers[i].data) free(cs->containers[i].data);
            cs->count--;
            cs->containers[i] = cs->containers[cs->count];
            memset(&cs->containers[cs->count], 0, sizeof(Container));
            return 0;
        }
    }
    return -1;
}

int containers_count(ContainersState* cs) {
    return cs ? cs->count : 0;
}

static ContainersState state = {0};

ContainersState* containers_module_state(void) {
    return &state;
}

Module* containers_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "containers", &state, containers_init, containers_run, containers_cleanup);
    }
    return &m;
}
