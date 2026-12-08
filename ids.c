#include "ids.h"
#include "context.h"



void ids_init(void* state) {
    IdsState* is = (IdsState*)state;
    is->count = 0;
    is->max = MAX_IDS;
    is->recycled_count = 0;
}

void ids_run(void* state) {
    IdsState* is = (IdsState*)state;
    if (!is) return;
    int valid_count = 0;
    for (int i = 0; i < is->count; i++) {
        if (is->issued_ids[i] > 0) valid_count++;
    }
    if (valid_count > 0) {
        context_add_reward(0.1f, 0);
    }
}

void ids_cleanup(void* state) {
    (void)state;
}

int ids_issue(IdsState* is) {
    if (!is || is->count >= is->max) return -1;
    int id = is->count + 1;
    is->issued_ids[is->count++] = id;
    return id;
}

void ids_recycle(IdsState* is, int id) {
    if (!is) return;
    for (int i = 0; i < is->count; i++) {
        if (is->issued_ids[i] == id) {
            is->issued_ids[i] = -1;
            is->recycled_count++;
            return;
        }
    }
}

int ids_is_valid(IdsState* is, int id) {
    if (!is) return 0;
    for (int i = 0; i < is->count; i++) {
        if (is->issued_ids[i] == id) return 1;
    }
    return 0;
}

int ids_count(IdsState* is) {
    return is ? is->count : 0;
}

static IdsState ids_state = {0};

IdsState* ids_module_state(void) {
    return &ids_state;
}

Module* ids_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "ids", &ids_state, ids_init, ids_run, ids_cleanup);
    }
    return &m;
}
