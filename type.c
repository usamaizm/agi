#include "type.h"
#include "memory_safety.h"
#include <string.h>

static TypeState state = {0};

/* Text NUL-terminated within the field, zero-padded past
 * the NUL; empty only where allow_empty. */
static int type_padded_field(const char* field, size_t size,
                             int allow_empty) {
    size_t i = 0;
    while (i < size && field[i] != '\0') i++;
    if (i == size || (i == 0 && !allow_empty)) return 0;
    for (i++; i < size; i++) {
        if (field[i] != '\0') return 0;
    }
    return 1;
}

static int type_fits(const char* text, size_t size) {
    return text && text[0] != '\0' && strlen(text) < size;
}

void type_init(void* state_ptr) {
    TypeState* ts = (TypeState*)state_ptr;
    if (ts) memset(ts, 0, sizeof(*ts));
}

void type_run(void* state_ptr) {
    /* Ticking sizes and qualifies nothing. */
    (void)state_ptr;
}

void type_cleanup(void* state_ptr) {
    TypeState* ts = (TypeState*)state_ptr;
    if (ts) memset(ts, 0, sizeof(*ts));
}

void type_define(TypeState* ts, const char* name, const char* kind, size_t size_bytes) {
    if (!ts || !type_fits(name, sizeof(ts->current.name)) ||
        !type_fits(kind, sizeof(ts->current.kind))) {
        return;
    }
    memset(&ts->current, 0, sizeof(ts->current));
    safe_strcpy(ts->current.name, name, sizeof(ts->current.name));
    safe_strcpy(ts->current.kind, kind, sizeof(ts->current.kind));
    ts->current.size_bytes = size_bytes;
    ts->initialized = 1;
}

void type_set_pointer_depth(TypeState* ts, int pointer_depth) {
    if (!ts || !ts->initialized || pointer_depth < 0) return;
    ts->current.pointer_depth = pointer_depth;
}

void type_set_const(TypeState* ts, int is_const) {
    if (!ts || !ts->initialized ||
        (is_const != 0 && is_const != 1)) {
        return;
    }
    ts->current.is_const = is_const;
}

const TypeDescriptor* type_descriptor(TypeState* ts) {
    if (!ts || !ts->initialized) return NULL;
    return &ts->current;
}

int type_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(TypeReportMsg)) {
        return -1;
    }
    TypeReportMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    if (!type_padded_field(payload.name, sizeof(payload.name), 0) ||
        !type_padded_field(payload.kind, sizeof(payload.kind), 0) ||
        payload.pointer_depth < 0 ||
        (payload.is_const != 0 && payload.is_const != 1) ||
        payload.size_bytes > (uint64_t)SIZE_MAX) {
        return -1;
    }
    memset(&state.current, 0, sizeof(state.current));
    safe_strcpy(state.current.name, payload.name, sizeof(state.current.name));
    safe_strcpy(state.current.kind, payload.kind, sizeof(state.current.kind));
    state.current.size_bytes = (size_t)payload.size_bytes;
    state.current.pointer_depth = payload.pointer_depth;
    state.current.is_const = payload.is_const;
    state.initialized = 1;
    return 0;
}

TypeState* type_module_state(void) {
    return &state;
}

Module* type_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "type", &state, type_init, type_run, type_cleanup);
    }
    return &m;
}
