#include "id.h"
#include <string.h>
#include "context.h"
#include "memory_safety.h"



void id_init(void* state) {
    IdState* is = (IdState*)state;
    is->next_id = 1;
    is->last_issued = 0;
    is->prefix[0] = '\0';
    is->issued_count = 0;
}

void id_run(void* state) {
    IdState* is = (IdState*)state;
    if (!is) return;
    if (is->issued_count > 0) {
        context_add_reward(0.1f, 0);
    }
}

void id_cleanup(void* state) {
    (void)state;
}

int id_next(IdState* is) {
    if (!is) return -1;
    int id = is->next_id++;
    is->last_issued = id;
    is->issued_count++;
    return id;
}

int id_peek(IdState* is) {
    if (!is) return -1;
    return is->next_id;
}

void id_reset(IdState* is) {
    if (!is) return;
    is->next_id = 1;
    is->last_issued = 0;
    is->issued_count = 0;
}

void id_set_prefix(IdState* is, const char* prefix) {
    if (!is || !prefix) return;
    strncpy(is->prefix, prefix, sizeof(is->prefix) - 1);
    is->prefix[sizeof(is->prefix) - 1] = '\0';
}

static IdState id_state = {0};

IdState* id_module_state(void) {
    return &id_state;
}

Module* id_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "id", &id_state, id_init, id_run, id_cleanup);
    }
    return &m;
}
