#include "field.h"
#include "memory_safety.h"
#include <string.h>

static FieldState state = {0};

/* Text NUL-terminated within the field, zero-padded past
 * the NUL; empty only where allow_empty. */
static int field_padded_field(const char* field, size_t size,
                              int allow_empty) {
    size_t i = 0;
    while (i < size && field[i] != '\0') i++;
    if (i == size || (i == 0 && !allow_empty)) return 0;
    for (i++; i < size; i++) {
        if (field[i] != '\0') return 0;
    }
    return 1;
}

static int field_fits(const char* text, size_t size) {
    return text && text[0] != '\0' && strlen(text) < size;
}

void field_init(void* state_ptr) {
    FieldState* fs = (FieldState*)state_ptr;
    if (fs) memset(fs, 0, sizeof(*fs));
}

void field_run(void* state_ptr) {
    /* Ticking lays out and moves nothing. */
    (void)state_ptr;
}

void field_cleanup(void* state_ptr) {
    FieldState* fs = (FieldState*)state_ptr;
    if (fs) memset(fs, 0, sizeof(*fs));
}

void field_define(FieldState* fs, const char* name, const char* type_name, size_t offset_bytes, size_t size_bytes) {
    if (!fs || !field_fits(name, sizeof(fs->current.name)) ||
        !field_fits(type_name, sizeof(fs->current.type_name)) ||
        size_bytes == 0) {
        return;
    }
    memset(&fs->current, 0, sizeof(fs->current));
    safe_strcpy(fs->current.name, name, sizeof(fs->current.name));
    safe_strcpy(fs->current.type_name, type_name, sizeof(fs->current.type_name));
    fs->current.offset_bytes = offset_bytes;
    fs->current.size_bytes = size_bytes;
    fs->initialized = 1;
}

void field_set_mutable(FieldState* fs, int mutable_flag) {
    if (!fs || !fs->initialized ||
        (mutable_flag != 0 && mutable_flag != 1)) {
        return;
    }
    fs->current.mutable_flag = mutable_flag;
}

const FieldDescriptor* field_descriptor(FieldState* fs) {
    if (!fs || !fs->initialized) return NULL;
    return &fs->current;
}

int field_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(FieldReportMsg)) {
        return -1;
    }
    FieldReportMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    if (!field_padded_field(payload.name, sizeof(payload.name), 0) ||
        !field_padded_field(payload.type_name,
                            sizeof(payload.type_name), 0) ||
        payload.size_bytes == 0 ||
        payload.offset_bytes > (uint64_t)SIZE_MAX ||
        payload.size_bytes > (uint64_t)SIZE_MAX ||
        (payload.mutable_flag != 0 && payload.mutable_flag != 1)) {
        return -1;
    }
    memset(&state.current, 0, sizeof(state.current));
    safe_strcpy(state.current.name, payload.name, sizeof(state.current.name));
    safe_strcpy(state.current.type_name, payload.type_name, sizeof(state.current.type_name));
    state.current.offset_bytes = (size_t)payload.offset_bytes;
    state.current.size_bytes = (size_t)payload.size_bytes;
    state.current.mutable_flag = payload.mutable_flag;
    state.initialized = 1;
    return 0;
}

FieldState* field_module_state(void) {
    return &state;
}

Module* field_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "field", &state, field_init, field_run, field_cleanup);
    }
    return &m;
}
