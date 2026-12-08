#include "make.h"

#include <stdio.h>
#include <string.h>

static MakeState make_state;
static Module make_mod;

void make_init(void* state) {
    MakeState* m = (MakeState*)state;
    if (!m) return;
    m->target_count = 0;
    m->current_target[0] = '\0';
    m->verbose = 0;
    m->last_build_time = 0;
    printf("[Make] Initialized\n");
}

/* Build execution is unavailable until a real command adapter is configured. */
void make_run(void* state) {
    (void)state;
}

void make_cleanup(void* state) {
    (void)state;
    printf("[Make] Cleanup done\n");
}

int make_add_target(MakeState* m, const char* name, const char* recipe, const char* deps) {
    if (!m || !name || !recipe || !deps || m->target_count >= MAX_MAKE_TARGETS) {
        return -1;
    }
    MakeTarget* t = &m->targets[m->target_count++];
    strncpy(t->name, name, sizeof(t->name) - 1);
    t->name[sizeof(t->name) - 1] = '\0';
    strncpy(t->recipe, recipe, sizeof(t->recipe) - 1);
    t->recipe[sizeof(t->recipe) - 1] = '\0';
    strncpy(t->dependencies, deps, sizeof(t->dependencies) - 1);
    t->dependencies[sizeof(t->dependencies) - 1] = '\0';
    t->is_built = 0;
    t->last_build = 0;
    return 0;
}

int make_build(MakeState* m, const char* target) {
    if (!m || !target) return -1;
    /* Never mark a target built unless a real build executor reports success. */
    return -1;
}

void make_clean(MakeState* m) {
    if (!m) return;
    for (int i = 0; i < m->target_count; i++) {
        m->targets[i].is_built = 0;
    }
    printf("[Make] Cleaned all targets\n");
}

MakeState* make_module_state(void) {
    return &make_state;
}

Module* make_module(void) {
    if (!make_mod.name[0]) {
        module_create(&make_mod, "make", &make_state, make_init, make_run, make_cleanup);
    }
    return &make_mod;
}
