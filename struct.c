#include "struct.h"
#include "memory_safety.h"
#include <string.h>

static StructState state = {0};

/* Text NUL-terminated within the field, zero-padded past
 * the NUL; empty only where allow_empty. */
static int struct_padded_field(const char* field, size_t size,
                               int allow_empty) {
    size_t i = 0;
    while (i < size && field[i] != '\0') i++;
    if (i == size || (i == 0 && !allow_empty)) return 0;
    for (i++; i < size; i++) {
        if (field[i] != '\0') return 0;
    }
    return 1;
}

void struct_init(void* state_ptr) {
    StructState* ss = (StructState*)state_ptr;
    if (ss) memset(ss, 0, sizeof(*ss));
}

void struct_run(void* state_ptr) {
    /* Ticking lays out nothing and moves no flag. */
    (void)state_ptr;
}

void struct_cleanup(void* state_ptr) {
    StructState* ss = (StructState*)state_ptr;
    if (ss) memset(ss, 0, sizeof(*ss));
}

void struct_define(StructState* ss, const char* name, size_t size_bytes, int field_count) {
    if (!ss || !name || name[0] == '\0' ||
        strlen(name) >= sizeof(ss->current.name) ||
        field_count < 0 ||
        (field_count > 0 && size_bytes == 0)) {
        return;
    }
    memset(&ss->current, 0, sizeof(ss->current));
    safe_strcpy(ss->current.name, name, sizeof(ss->current.name));
    ss->current.size_bytes = size_bytes;
    ss->current.field_count = field_count;
    ss->initialized = 1;
}

void struct_set_packed(StructState* ss, int packed) {
    if (!ss || !ss->initialized ||
        (packed != 0 && packed != 1)) {
        return;
    }
    ss->current.packed = packed;
}

const StructDescriptor* struct_descriptor(StructState* ss) {
    if (!ss || !ss->initialized) return NULL;
    return &ss->current;
}

int struct_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(StructReportMsg)) {
        return -1;
    }
    StructReportMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    if (!struct_padded_field(payload.name, sizeof(payload.name), 0) ||
        payload.field_count < 0 ||
        (payload.field_count > 0 && payload.size_bytes == 0) ||
        payload.size_bytes > (uint64_t)SIZE_MAX ||
        (payload.packed != 0 && payload.packed != 1)) {
        return -1;
    }
    memset(&state.current, 0, sizeof(state.current));
    safe_strcpy(state.current.name, payload.name, sizeof(state.current.name));
    state.current.size_bytes = (size_t)payload.size_bytes;
    state.current.field_count = payload.field_count;
    state.current.packed = payload.packed;
    state.initialized = 1;
    return 0;
}

StructState* struct_module_state(void) {
    return &state;
}

Module* struct_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "struct", &state, struct_init, struct_run, struct_cleanup);
    }
    return &m;
}
