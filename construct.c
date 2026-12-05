#include "construct.h"
#include <string.h>
#include <stdio.h>

void construct_init(void* state) {
    ConstructState* cs = (ConstructState*)state;
    cs->construction_count = 0;
    cs->destruction_count = 0;
    cs->active_objects = 0;
    cs->last_constructed_id = 0;
    cs->last_type[0] = '\0';
}

void construct_run(void* state) {
    ConstructState* cs = (ConstructState*)state;
    printf("[construct] %d active, %d constructed, %d destroyed\n",
           cs->active_objects, cs->construction_count, cs->destruction_count);
}

void construct_cleanup(void* state) {
    (void)state;
}

int construct_create(ConstructState* cs, const char* type, int initial_value) {
    (void)initial_value;
    if (!cs || !type) return -1;

    cs->construction_count++;
    cs->active_objects++;
    cs->last_constructed_id = cs->construction_count;

    strncpy(cs->last_type, type, sizeof(cs->last_type) - 1);
    cs->last_type[sizeof(cs->last_type) - 1] = '\0';

    printf("[construct] Created #%d (%s) active=%d\n",
           cs->last_constructed_id, type, cs->active_objects);
    return cs->last_constructed_id;
}

int construct_destroy(ConstructState* cs, int object_id) {
    if (!cs || object_id <= 0) return -1;

    cs->destruction_count++;
    if (cs->active_objects > 0) cs->active_objects--;

    printf("[construct] Destroyed #%d active=%d\n", object_id, cs->active_objects);
    return 0;
}

int construct_active_count(ConstructState* cs) {
    return cs ? cs->active_objects : 0;
}

const char* construct_last_type(ConstructState* cs) {
    return cs ? cs->last_type : NULL;
}

static ConstructState state = {0};

ConstructState* construct_module_state(void) {
    return &state;
}

Module* construct_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "construct", &state, construct_init, construct_run, construct_cleanup);
    }
    return &m;
}
