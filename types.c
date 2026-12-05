#include "types.h"
#include <string.h>

static TypesState state = {0};

void types_init(void* state_ptr) {
    TypesState* ts = (TypesState*)state_ptr;
    if (!ts) return;
    memset(ts, 0, sizeof(TypesState));
}

void types_run(void* state_ptr) {
    TypesState* ts = (TypesState*)state_ptr;
    if (!ts) return;
    ts->pointer_type_count = 0;
    for (int i = 0; i < ts->type_count; i++) {
        if (ts->entries[i].pointer_depth > 0) ts->pointer_type_count++;
    }
}

void types_cleanup(void* state_ptr) {
    (void)state_ptr;
}

int types_add(TypesState* ts, const TypeDescriptor* descriptor) {
    if (!ts || !descriptor || ts->type_count >= TYPES_MAX) return -1;
    for (int i = 0; i < ts->type_count; i++) {
        if (strcmp(ts->entries[i].name, descriptor->name) == 0) {
            ts->entries[i] = *descriptor;
            return i;
        }
    }
    ts->entries[ts->type_count] = *descriptor;
    return ts->type_count++;
}

const TypeDescriptor* types_find(TypesState* ts, const char* name) {
    if (!ts || !name) return NULL;
    for (int i = 0; i < ts->type_count; i++) {
        if (strcmp(ts->entries[i].name, name) == 0) return &ts->entries[i];
    }
    return NULL;
}

int types_count(TypesState* ts) {
    return ts ? ts->type_count : 0;
}

TypesState* types_module_state(void) {
    return &state;
}

Module* types_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "types", &state, types_init, types_run, types_cleanup);
    }
    return &m;
}
