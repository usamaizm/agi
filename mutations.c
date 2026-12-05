#include "mutations.h"
#include <string.h>

static MutationsState state = {0};

void mutations_init(void* state_ptr) {
    MutationsState* ms = (MutationsState*)state_ptr;
    if (!ms) return;
    memset(ms, 0, sizeof(MutationsState));
    ms->next_id = 1;
}

void mutations_run(void* state_ptr) {
    MutationsState* ms = (MutationsState*)state_ptr;
    if (!ms) return;
    ms->approved_count = 0;
    for (int i = 0; i < ms->mutation_count; i++) {
        if (ms->entries[i].approved) ms->approved_count++;
    }
}

void mutations_cleanup(void* state_ptr) {
    (void)state_ptr;
}

int mutations_add(MutationsState* ms, const MutationDescriptor* descriptor) {
    if (!ms || !descriptor || ms->mutation_count >= MUTATIONS_MAX) return -1;
    MutationDescriptor copy = *descriptor;
    if (copy.id <= 0) copy.id = ms->next_id++;
    ms->entries[ms->mutation_count] = copy;
    return ms->mutation_count++;
}

int mutations_set_approved(MutationsState* ms, int id, int approved) {
    if (!ms || id <= 0) return -1;
    for (int i = 0; i < ms->mutation_count; i++) {
        if (ms->entries[i].id == id) {
            ms->entries[i].approved = approved ? 1 : 0;
            return 0;
        }
    }
    return -1;
}

int mutations_count(MutationsState* ms) {
    return ms ? ms->mutation_count : 0;
}

MutationsState* mutations_module_state(void) {
    return &state;
}

Module* mutations_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "mutations", &state, mutations_init, mutations_run, mutations_cleanup);
    }
    return &m;
}
