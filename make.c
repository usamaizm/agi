#include "make.h"
#include <stdio.h>
#include <string.h>
#include <time.h>

static MakeState make_state;
static Module make_mod;

void make_init(void* state) {
    MakeState* m = (MakeState*)state;
    m->target_count = 0;
    m->current_target[0] = '\0';
    m->verbose = 0;
    m->last_build_time = 0;
    printf("[Make] Initialized\n");
}

void void make_run(void* state) {
    /* Targets are metadata only until a real recipe executor is connected. */
    (void)state;
}

void make_cleanup(void* state) {
    (void)state;
    printf("[Make] Cleanup done\n");
}

int make_add_target(MakeState* m, const char* name, const char* recipe, const char* deps) {
    if (m->target_count >= MAX_MAKE_TARGETS) return -1;
    MakeTarget* t = &m->targets[m->target_count++];
    strncpy(t->name, name, 31);
    strncpy(t->recipe, recipe, 127);
    strncpy(t->dependencies, deps, 63);
    t->is_built = 0;
    t->last_build = 0;
    return 0;
}

int int make_build(MakeState* m, const char* target) {
    if (!m || !target) return -1;

    /* Do not report a target built without executing and checking its recipe. */
    return -1;
}

void make_clean(MakeState* m) {
    for (int i = 0; i < m->target_count; i++) {
        m->targets[i].is_built = 0;
    }
    printf("[Make] Cleaned all targets\n");
}

MakeState* make_module_state(void) {
    return &make_state;
}

Module* make_module(void) {
    module_create(&make_mod, "make", &make_state, make_init, make_run, make_cleanup);
    return &make_mod;
}