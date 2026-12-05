#include "includes.h"
#include <string.h>

static IncludesState state = {0};

void includes_init(void* state_ptr) {
    IncludesState* is = (IncludesState*)state_ptr;
    if (!is) return;
    memset(is, 0, sizeof(IncludesState));
}

void includes_run(void* state_ptr) {
    IncludesState* is = (IncludesState*)state_ptr;
    if (!is) return;
    is->unresolved_count = 0;
    for (int i = 0; i < is->include_count; i++) {
        if (!is->entries[i].resolved) is->unresolved_count++;
    }
}

void includes_cleanup(void* state_ptr) {
    (void)state_ptr;
}

int includes_add(IncludesState* is, const IncludeDescriptor* descriptor) {
    if (!is || !descriptor || is->include_count >= INCLUDES_MAX) return -1;
    is->entries[is->include_count] = *descriptor;
    return is->include_count++;
}

int includes_count(IncludesState* is) {
    return is ? is->include_count : 0;
}

IncludesState* includes_module_state(void) {
    return &state;
}

Module* includes_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "includes", &state, includes_init, includes_run, includes_cleanup);
    }
    return &m;
}
