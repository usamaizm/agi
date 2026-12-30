/*
 * identifications.c — recorded identifications, exact and
 * unverified. Duplicate ids or names reject instead of silently
 * shadowing an earlier entry.
 */
#include "identifications.h"
#include "memory_safety.h"
#include "id.h"
#include <string.h>

static IdentificationsState state = {0};

void identifications_init(void* state_ptr) {
    IdentificationsState* is = (IdentificationsState*)state_ptr;
    if (!is) return;
    memset(is, 0, sizeof(IdentificationsState));
    is->last_lookup = -1;
}

void identifications_run(void* state_ptr) {
    (void)state_ptr;
}

void identifications_cleanup(void* state_ptr) {
    (void)state_ptr;
}

static int identifications_has_name(const IdentificationsState* is,
                                    const char* name) {
    for (int i = 0; i < is->count && i < MAX_ENTRIES; i++) {
        if (strcmp(is->entries[i].name, name) == 0) return 1;
    }
    return 0;
}

int identifications_register(IdentificationsState* is,
                             const char* name, int type) {
    if (!is || type < 0 || !name || !name[0] ||
        strlen(name) >= sizeof(is->entries[0].name) ||
        is->count >= MAX_ENTRIES ||
        identifications_has_name(is, name)) {
        return -1;
    }
    int id = id_next(id_module_state());
    if (id < 0) return -1;
    IdentificationState* entry = &is->entries[is->count];
    identification_create(entry, id, name, type);
    if (entry->id != id) return -1;
    is->count++;
    is->last_lookup = id;
    return id;
}

IdentificationState* identifications_lookup(IdentificationsState* is,
                                            int id) {
    if (!is || id < 1) return NULL;
    for (int i = 0; i < is->count && i < MAX_ENTRIES; i++) {
        if (is->entries[i].id == id) {
            is->last_lookup = id;
            return &is->entries[i];
        }
    }
    return NULL;
}

int identifications_find_by_name(IdentificationsState* is,
                                 const char* name) {
    if (!is || !name || !name[0]) return -1;
    for (int i = 0; i < is->count && i < MAX_ENTRIES; i++) {
        if (strcmp(is->entries[i].name, name) == 0) {
            return is->entries[i].id;
        }
    }
    return -1;
}

void identifications_verify_all(IdentificationsState* is) {
    if (!is) return;
    for (int i = 0; i < is->count && i < MAX_ENTRIES; i++) {
        identification_verify(&is->entries[i]);
    }
}

int identifications_count(IdentificationsState* is) {
    return is ? is->count : 0;
}

static int identifications_padded_field(const char* field, size_t size,
                                        int nonempty) {
    size_t len = 0;
    while (len < size && field[len] != '\0') len++;
    if (len == size || (nonempty && len == 0)) return 0;
    for (size_t i = len + 1; i < size; i++) {
        if (field[i] != '\0') return 0;
    }
    return 1;
}

int identifications_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(IdentificationMsg)) {
        return -1;
    }
    IdentificationMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    if (payload.id < 1 || payload.type < 0 ||
        payload.created_at < 0 ||
        !identifications_padded_field(payload.name,
                                      sizeof(payload.name), 1) ||
        !identifications_padded_field(payload.metadata,
                                      sizeof(payload.metadata), 0) ||
        state.count >= MAX_ENTRIES ||
        identifications_has_name(&state, payload.name)) {
        return -1;
    }
    for (int i = 0; i < state.count; i++) {
        if (state.entries[i].id == payload.id) return -1;
    }
    IdentificationState* entry = &state.entries[state.count];
    memset(entry, 0, sizeof(*entry));
    entry->id = payload.id;
    safe_strcpy(entry->name, payload.name, sizeof(entry->name));
    entry->type = payload.type;
    entry->created_at = (time_t)payload.created_at;
    entry->verified_flag = 0;
    safe_strcpy(entry->metadata, payload.metadata, sizeof(entry->metadata));
    state.count++;
    state.last_lookup = payload.id;
    return 0;
}

IdentificationsState* identifications_module_state(void) {
    return &state;
}

Module* identifications_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "identifications", &state,
                      identifications_init, identifications_run,
                      identifications_cleanup);
    }
    return &m;
}
