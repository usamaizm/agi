#include "make.h"

#include <string.h>

static MakeState make_state;

static int make_padded(const char* field, size_t size, int allow_empty) {
    size_t i = 0;
    while (i < size && field[i] != '\0') i++;
    if (i == size || (i == 0 && !allow_empty)) return 0;
    for (i++; i < size; i++) {
        if (field[i] != '\0') return 0;
    }
    return 1;
}

static MakeTarget* make_find(MakeState* m, const char* name) {
    if (!m || !name || m->target_count < 0 ||
        m->target_count > MAX_MAKE_TARGETS) {
        return NULL;
    }
    for (int i = 0; i < m->target_count; i++) {
        if (strcmp(m->targets[i].name, name) == 0) return &m->targets[i];
    }
    return NULL;
}

void make_init(void* state) {
    MakeState* m = (MakeState*)state;
    if (!m) return;
    memset(m, 0, sizeof(MakeState));
}

/* Build execution is unavailable until a real command adapter
 * is configured; ticking builds nothing. */
void make_run(void* state) {
    (void)state;
}

void make_cleanup(void* state) {
    make_init(state);
}

int make_add_target(MakeState* m, const char* name, const char* recipe,
                    const char* deps) {
    if (!m || !name || !name[0] || strlen(name) >= 32 || !recipe ||
        strlen(recipe) >= 128 || !deps || strlen(deps) >= 64 ||
        m->target_count < 0 || m->target_count >= MAX_MAKE_TARGETS ||
        make_find(m, name) != NULL) {
        return -1; /* never truncates into a collision */
    }
    MakeTarget* t = &m->targets[m->target_count++];
    memset(t, 0, sizeof(*t));
    memcpy(t->name, name, strlen(name) + 1);
    memcpy(t->recipe, recipe, strlen(recipe) + 1);
    memcpy(t->dependencies, deps, strlen(deps) + 1);
    t->is_built = 0;
    t->last_build = 0;
    return 0;
}

int make_build(MakeState* m, const char* target) {
    if (!m || !target) return -1;
    /* Never mark a target built unless a real build executor
     * reports success. */
    return -1;
}

void make_clean(MakeState* m) {
    if (!m || m->target_count < 0 ||
        m->target_count > MAX_MAKE_TARGETS) {
        return;
    }
    for (int i = 0; i < m->target_count; i++) {
        m->targets[i].is_built = 0;
    }
}

int make_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(MakeReportMsg)) {
        return -1;
    }
    MakeReportMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    if (!make_padded(payload.name, sizeof(payload.name), 0) ||
        !make_padded(payload.recipe, sizeof(payload.recipe), 1) ||
        !make_padded(payload.dependencies,
                     sizeof(payload.dependencies), 1) ||
        (payload.is_built != 0 && payload.is_built != 1) ||
        payload.last_build < 0 ||
        make_state.target_count < 0 ||
        make_state.target_count >= MAX_MAKE_TARGETS ||
        make_find(&make_state, payload.name) != NULL) {
        return -1;
    }
    MakeTarget* t = &make_state.targets[make_state.target_count++];
    memset(t, 0, sizeof(*t));
    memcpy(t->name, payload.name, sizeof(t->name));
    memcpy(t->recipe, payload.recipe, sizeof(t->recipe));
    memcpy(t->dependencies, payload.dependencies,
           sizeof(t->dependencies));
    t->is_built = payload.is_built;
    t->last_build = (time_t)payload.last_build;
    return 0;
}

MakeState* make_module_state(void) {
    return &make_state;
}

Module* make_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "make", &make_state, make_init, make_run,
                      make_cleanup);
    }
    return &m;
}
