#include "invariants.h"
#include <string.h>

static InvariantsState state = {0};

void invariants_init(void* state_ptr) {
    InvariantsState* is = (InvariantsState*)state_ptr;
    if (!is) return;
    memset(is, 0, sizeof(InvariantsState));
}

void invariants_run(void* state_ptr) {
    InvariantsState* is = (InvariantsState*)state_ptr;
    if (!is) return;
    is->broken_count = 0;
    for (int i = 0; i < is->invariant_count; i++) {
        if (!is->entries[i].satisfied) is->broken_count++;
    }
}

void invariants_cleanup(void* state_ptr) {
    (void)state_ptr;
}

int invariants_add(InvariantsState* is, const InvariantDescriptor* descriptor) {
    if (!is || !descriptor || is->invariant_count >= INVARIANTS_MAX) return -1;
    is->entries[is->invariant_count] = *descriptor;
    return is->invariant_count++;
}

int invariants_set_satisfied(InvariantsState* is, const char* name, int satisfied) {
    if (!is || !name) return -1;
    for (int i = 0; i < is->invariant_count; i++) {
        if (strcmp(is->entries[i].name, name) == 0) {
            is->entries[i].satisfied = satisfied ? 1 : 0;
            return 0;
        }
    }
    return -1;
}

int invariants_count(InvariantsState* is) {
    return is ? is->invariant_count : 0;
}

InvariantsState* invariants_module_state(void) {
    return &state;
}

Module* invariants_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "invariants", &state, invariants_init, invariants_run, invariants_cleanup);
    }
    return &m;
}
