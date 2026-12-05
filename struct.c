#include "struct.h"
#include <string.h>
#include "context.h"

static StructState state = {0};

void struct_init(void* state_ptr) {
    StructState* ss = (StructState*)state_ptr;
    if (!ss) return;
    memset(ss, 0, sizeof(StructState));
}

void struct_run(void* state_ptr) {
    StructState* ss = (StructState*)state_ptr;
    if (!ss) return;
    if (ss->initialized && ss->current.name[0] != '\0') {
        context_add_reward(0.1f, 0);
    }
}

void struct_cleanup(void* state_ptr) {
    (void)state_ptr;
}

void struct_define(StructState* ss, const char* name, size_t size_bytes, int field_count) {
    if (!ss || !name) return;
    strncpy(ss->current.name, name, sizeof(ss->current.name) - 1);
    ss->current.name[sizeof(ss->current.name) - 1] = '\0';
    ss->current.size_bytes = size_bytes;
    ss->current.field_count = field_count;
    ss->initialized = 1;
}

void struct_set_packed(StructState* ss, int packed) {
    if (!ss) return;
    ss->current.packed = packed ? 1 : 0;
}

const StructDescriptor* struct_descriptor(StructState* ss) {
    if (!ss || !ss->initialized) return NULL;
    return &ss->current;
}

StructState* struct_module_state(void) {
    return &state;
}

Module* struct_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "struct", &state, struct_init, struct_run, struct_cleanup);
    }
    return &m;
}
