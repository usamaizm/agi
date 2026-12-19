/*
 * identification.c — one recorded identification. Recording
 * is exact and unverified; only an explicit producer assertion
 * (identification_verify) may mark it verified, and only after
 * something was actually recorded.
 */
#include "identification.h"
#include <string.h>
#include <time.h>

static IdentificationState state = {0};

void identification_init(void* state_ptr) {
    IdentificationState* ids = (IdentificationState*)state_ptr;
    if (!ids) return;
    memset(ids, 0, sizeof(IdentificationState));
}

void identification_run(void* state_ptr) {
    (void)state_ptr;
}

void identification_cleanup(void* state_ptr) {
    (void)state_ptr;
}

void identification_create(IdentificationState* ids, int id,
                           const char* name, int type) {
    if (!ids || id < 1 || type < 0 || !name || !name[0] ||
        strlen(name) >= sizeof(ids->name)) {
        return;
    }
    memset(ids, 0, sizeof(IdentificationState));
    ids->id = id;
    strcpy(ids->name, name);
    ids->type = type;
    ids->created_at = time(NULL);
    ids->verified_flag = 0;
}

void identification_verify(IdentificationState* ids) {
    if (!ids || ids->id < 1 || !ids->name[0]) return;
    ids->verified_flag = 1;
}

int identification_is_verified(IdentificationState* ids) {
    return ids ? ids->verified_flag : 0;
}

void identification_get_name(IdentificationState* ids, char* out,
                             int max) {
    if (!ids || !out || max <= 0) return;
    size_t len = strlen(ids->name);
    if (len >= (size_t)max) len = (size_t)max - 1;
    memcpy(out, ids->name, len);
    out[len] = '\0';
}

/* Zero-padded fixed field: NUL-terminated within the field and
 * all padding after the terminator is zero. */
static int identification_padded_field(const char* field, size_t size,
                                       int nonempty) {
    size_t len = 0;
    while (len < size && field[len] != '\0') len++;
    if (len == size || (nonempty && len == 0)) return 0;
    for (size_t i = len + 1; i < size; i++) {
        if (field[i] != '\0') return 0;
    }
    return 1;
}

int identification_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(IdentificationMsg)) {
        return -1;
    }
    IdentificationMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    if (payload.id < 1 || payload.type < 0 ||
        payload.created_at < 0 ||
        !identification_padded_field(payload.name,
                                     sizeof(payload.name), 1) ||
        !identification_padded_field(payload.metadata,
                                     sizeof(payload.metadata), 0)) {
        return -1;
    }
    memset(&state, 0, sizeof(state));
    state.id = payload.id;
    strcpy(state.name, payload.name);
    state.type = payload.type;
    state.created_at = (time_t)payload.created_at;
    state.verified_flag = 0;
    strcpy(state.metadata, payload.metadata);
    return 0;
}

IdentificationState* identification_module_state(void) {
    return &state;
}

Module* identification_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "identification", &state,
                      identification_init, identification_run,
                      identification_cleanup);
    }
    return &m;
}
