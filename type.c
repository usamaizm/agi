#include "type.h"
#include <string.h>
#include "context.h"

static TypeState state = {0};

void type_init(void* state_ptr) {
    TypeState* ts = (TypeState*)state_ptr;
    if (!ts) return;
    memset(ts, 0, sizeof(TypeState));
}

void type_run(void* state_ptr) {
    TypeState* ts = (TypeState*)state_ptr;
    if (!ts) return;
    if (ts->initialized && ts->current.name[0] != '\0') {
        context_add_reward(0.1f, 0);
    }
}

void type_cleanup(void* state_ptr) {
    (void)state_ptr;
}

void type_define(TypeState* ts, const char* name, const char* kind, size_t size_bytes) {
    if (!ts || !name || !kind) return;
    strncpy(ts->current.name, name, sizeof(ts->current.name) - 1);
    ts->current.name[sizeof(ts->current.name) - 1] = '\0';
    strncpy(ts->current.kind, kind, sizeof(ts->current.kind) - 1);
    ts->current.kind[sizeof(ts->current.kind) - 1] = '\0';
    ts->current.size_bytes = size_bytes;
    ts->initialized = 1;
}

void type_set_pointer_depth(TypeState* ts, int pointer_depth) {
    if (!ts) return;
    ts->current.pointer_depth = pointer_depth;
}

void type_set_const(TypeState* ts, int is_const) {
    if (!ts) return;
    ts->current.is_const = is_const ? 1 : 0;
}

const TypeDescriptor* type_descriptor(TypeState* ts) {
    if (!ts || !ts->initialized) return NULL;
    return &ts->current;
}

TypeState* type_module_state(void) {
    return &state;
}

Module* type_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "type", &state, type_init, type_run, type_cleanup);
    }
    return &m;
}
