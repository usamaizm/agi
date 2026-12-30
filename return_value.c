#include "return_value.h"
#include "memory_safety.h"
#include <string.h>

static ReturnValueState state = {0};

/* Text NUL-terminated within the field, zero-padded past
 * the NUL; empty only where allow_empty. */
static int return_value_padded_field(const char* field, size_t size,
                                     int allow_empty) {
    size_t i = 0;
    while (i < size && field[i] != '\0') i++;
    if (i == size || (i == 0 && !allow_empty)) return 0;
    for (i++; i < size; i++) {
        if (field[i] != '\0') return 0;
    }
    return 1;
}

static int return_value_fits(const char* text, size_t size,
                             int allow_empty) {
    return text && (allow_empty || text[0] != '\0') &&
           strlen(text) < size;
}

void return_value_init(void* state_ptr) {
    ReturnValueState* rs = (ReturnValueState*)state_ptr;
    if (rs) memset(rs, 0, sizeof(*rs));
}

void return_value_run(void* state_ptr) {
    /* Ticking moves no flag or code. */
    (void)state_ptr;
}

void return_value_cleanup(void* state_ptr) {
    ReturnValueState* rs = (ReturnValueState*)state_ptr;
    if (rs) memset(rs, 0, sizeof(*rs));
}

void return_value_define(ReturnValueState* rs, const char* type_name, const char* meaning) {
    if (!rs ||
        !return_value_fits(type_name, sizeof(rs->current.type_name), 0) ||
        !return_value_fits(meaning, sizeof(rs->current.meaning), 1)) {
        return;
    }
    memset(&rs->current, 0, sizeof(rs->current));
    safe_strcpy(rs->current.type_name, type_name, sizeof(rs->current.type_name));
    safe_strcpy(rs->current.meaning, meaning, sizeof(rs->current.meaning));
    rs->initialized = 1;
}

void return_value_set_nullable(ReturnValueState* rs, int nullable) {
    if (!rs || !rs->initialized ||
        (nullable != 0 && nullable != 1)) {
        return;
    }
    rs->current.nullable = nullable;
}

void return_value_set_error_code(ReturnValueState* rs, int error_code) {
    if (!rs || !rs->initialized) return;
    rs->current.error_code = error_code;
}

const ReturnValueDescriptor* return_value_descriptor(ReturnValueState* rs) {
    if (!rs || !rs->initialized) return NULL;
    return &rs->current;
}

int return_value_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(ReturnValueReportMsg)) {
        return -1;
    }
    ReturnValueReportMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    if (!return_value_padded_field(payload.type_name,
                                   sizeof(payload.type_name), 0) ||
        !return_value_padded_field(payload.meaning,
                                   sizeof(payload.meaning), 1) ||
        (payload.nullable != 0 && payload.nullable != 1)) {
        return -1;
    }
    memset(&state.current, 0, sizeof(state.current));
    safe_strcpy(state.current.type_name, payload.type_name, sizeof(state.current.type_name));
    safe_strcpy(state.current.meaning, payload.meaning, sizeof(state.current.meaning));
    state.current.nullable = payload.nullable;
    state.current.error_code = payload.error_code;
    state.initialized = 1;
    return 0;
}

ReturnValueState* return_value_module_state(void) {
    return &state;
}

Module* return_value_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "return_value", &state, return_value_init, return_value_run, return_value_cleanup);
    }
    return &m;
}
