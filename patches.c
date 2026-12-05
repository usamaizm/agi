#include "patches.h"
#include <string.h>

static PatchesState state = {0};

void patches_init(void* state_ptr) {
    PatchesState* ps = (PatchesState*)state_ptr;
    if (!ps) return;
    memset(ps, 0, sizeof(PatchesState));
    ps->next_id = 1;
}

void patches_run(void* state_ptr) {
    PatchesState* ps = (PatchesState*)state_ptr;
    if (!ps) return;
    ps->applied_count = 0;
    for (int i = 0; i < ps->patch_count; i++) {
        if (ps->entries[i].applied) ps->applied_count++;
    }
}

void patches_cleanup(void* state_ptr) {
    (void)state_ptr;
}

int patches_add(PatchesState* ps, const PatchDescriptor* descriptor) {
    if (!ps || !descriptor || ps->patch_count >= PATCHES_MAX) return -1;
    PatchDescriptor copy = *descriptor;
    if (copy.id <= 0) copy.id = ps->next_id++;
    ps->entries[ps->patch_count] = copy;
    return ps->patch_count++;
}

int patches_set_applied(PatchesState* ps, int id, int applied) {
    if (!ps || id <= 0) return -1;
    for (int i = 0; i < ps->patch_count; i++) {
        if (ps->entries[i].id == id) {
            ps->entries[i].applied = applied ? 1 : 0;
            return 0;
        }
    }
    return -1;
}

int patches_count(PatchesState* ps) {
    return ps ? ps->patch_count : 0;
}

PatchesState* patches_module_state(void) {
    return &state;
}

Module* patches_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "patches", &state, patches_init, patches_run, patches_cleanup);
    }
    return &m;
}
