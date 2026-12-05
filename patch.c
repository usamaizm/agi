#include "patch.h"
#include "module.h"
#include "context.h"
#include <string.h>
#include <stdio.h>
#include <time.h>

static PatchState state = {0};

void patch_init(void* state_ptr) {
    PatchState* ps = (PatchState*)state_ptr;
    if (!ps) return;
    memset(ps, 0, sizeof(PatchState));
    printf("[Patch] Module initialized\n");
}

void patch_run(void* state_ptr) {
    PatchState* ps = (PatchState*)state_ptr;
    SystemContext* ctx = agi_context();
    if (!ps || !ctx) return;

    if (ps->initialized) {
        if (ps->current.applied) {
            emit_action(ctx, ACTION_REWARD, 0.15f, 0);
        } else if (ps->current.line_end > ps->current.line_start) {
            emit_action(ctx, ACTION_REWARD, 0.05f, 0);
        }
    }
}

void patch_cleanup(void* state_ptr) {
    (void)state_ptr;
}

void patch_define(PatchState* ps, int id, const char* target_file, const char* summary) {
    if (!ps || !target_file || !summary) return;
    ps->current.id = id;
    strncpy(ps->current.target_file, target_file, sizeof(ps->current.target_file) - 1);
    ps->current.target_file[sizeof(ps->current.target_file) - 1] = '\0';
    strncpy(ps->current.summary, summary, sizeof(ps->current.summary) - 1);
    ps->current.summary[sizeof(ps->current.summary) - 1] = '\0';
    ps->initialized = 1;
}

void patch_set_lines(PatchState* ps, int line_start, int line_end) {
    if (!ps) return;
    ps->current.line_start = line_start;
    ps->current.line_end = line_end;
}

void patch_set_applied(PatchState* ps, int applied) {
    if (!ps) return;
    ps->current.applied = applied ? 1 : 0;
}

const PatchDescriptor* patch_descriptor(PatchState* ps) {
    if (!ps || !ps->initialized) return NULL;
    return &ps->current;
}

PatchState* patch_module_state(void) {
    return &state;
}

Module* patch_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "patch", &state, patch_init, patch_run, patch_cleanup);
    }
    return &m;
}
