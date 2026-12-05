#include "identifications.h"
#include "id.h"
#include <string.h>
#include "context.h"

void identifications_init(void* state) {
    IdentificationsState* is = (IdentificationsState*)state;
    is->count = 0;
    is->last_lookup = -1;
}

void identifications_run(void* state) {
    IdentificationsState* is = (IdentificationsState*)state;
    if (!is) return;
    int verified_count = 0;
    for (int i = 0; i < is->count; i++) {
        if (is->entries[i].verified_flag) verified_count++;
    }
    if (verified_count > 0) {
        context_add_reward(0.1f, 0);
    }
}

void identifications_cleanup(void* state) {
    (void)state;
}

int identifications_register(IdentificationsState* is, const char* name, int type) {
    if (!is || !name || is->count >= MAX_ENTRIES) return -1;
    int id = id_next(id_module_state());
    if (id < 0) return -1;
    identification_create(&is->entries[is->count], id, name, type);
    is->last_lookup = id;
    return is->entries[is->count++].id;
}

IdentificationState* identifications_lookup(IdentificationsState* is, int id) {
    if (!is) return NULL;
    for (int i = 0; i < is->count; i++) {
        if (is->entries[i].id == id) {
            is->last_lookup = id;
            return &is->entries[i];
        }
    }
    return NULL;
}

int identifications_find_by_name(IdentificationsState* is, const char* name) {
    if (!is || !name) return -1;
    for (int i = 0; i < is->count; i++) {
        if (strcmp(is->entries[i].name, name) == 0) {
            return is->entries[i].id;
        }
    }
    return -1;
}

void identifications_verify_all(IdentificationsState* is) {
    if (!is) return;
    for (int i = 0; i < is->count; i++) {
        identification_verify(&is->entries[i]);
    }
}

int identifications_count(IdentificationsState* is) {
    return is ? is->count : 0;
}

static IdentificationsState state = {0};

IdentificationsState* identifications_module_state(void) {
    return &state;
}

Module* identifications_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "identifications", &state, identifications_init, identifications_run, identifications_cleanup);
    }
    return &m;
}
