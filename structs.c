#include "structs.h"
#include <string.h>

static StructsState state = {0};

void structs_init(void* state_ptr) {
    StructsState* ss = (StructsState*)state_ptr;
    if (!ss) return;
    memset(ss, 0, sizeof(StructsState));
}

void structs_run(void* state_ptr) {
    StructsState* ss = (StructsState*)state_ptr;
    if (!ss) return;
    ss->packed_count = 0;
    for (int i = 0; i < ss->struct_count; i++) {
        if (ss->entries[i].packed) ss->packed_count++;
    }
}

void structs_cleanup(void* state_ptr) {
    (void)state_ptr;
}

int structs_add(StructsState* ss, const StructDescriptor* descriptor) {
    if (!ss || !descriptor || ss->struct_count >= STRUCTS_MAX) return -1;
    for (int i = 0; i < ss->struct_count; i++) {
        if (strcmp(ss->entries[i].name, descriptor->name) == 0) {
            ss->entries[i] = *descriptor;
            return i;
        }
    }
    ss->entries[ss->struct_count] = *descriptor;
    return ss->struct_count++;
}

const StructDescriptor* structs_find(StructsState* ss, const char* name) {
    if (!ss || !name) return NULL;
    for (int i = 0; i < ss->struct_count; i++) {
        if (strcmp(ss->entries[i].name, name) == 0) return &ss->entries[i];
    }
    return NULL;
}

int structs_set_packed(StructsState* ss, const char* name, int packed) {
    if (!ss || !name) return -1;
    for (int i = 0; i < ss->struct_count; i++) {
        if (strcmp(ss->entries[i].name, name) == 0) {
            ss->entries[i].packed = packed ? 1 : 0;
            return 0;
        }
    }
    return -1;
}

int structs_count(StructsState* ss) {
    return ss ? ss->struct_count : 0;
}

StructsState* structs_module_state(void) {
    return &state;
}

Module* structs_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "structs", &state, structs_init, structs_run, structs_cleanup);
    }
    return &m;
}
