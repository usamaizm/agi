#include "variable.h"
#include "memory_safety.h"
#include <string.h>

static VariableState state = {0};

/* Text NUL-terminated within the field, zero-padded past
 * the NUL; empty only where allow_empty. */
static int variable_padded_field(const char* field, size_t size,
                                 int allow_empty) {
    size_t i = 0;
    while (i < size && field[i] != '\0') i++;
    if (i == size || (i == 0 && !allow_empty)) return 0;
    for (i++; i < size; i++) {
        if (field[i] != '\0') return 0;
    }
    return 1;
}

static int variable_fits(const char* text, size_t size) {
    return text && text[0] != '\0' && strlen(text) < size;
}

void variable_init(void* state_ptr) {
    VariableState* vs = (VariableState*)state_ptr;
    if (vs) memset(vs, 0, sizeof(*vs));
}

void variable_run(void* state_ptr) {
    /* Ticking assigns nothing and moves no flag. */
    (void)state_ptr;
}

void variable_cleanup(void* state_ptr) {
    VariableState* vs = (VariableState*)state_ptr;
    if (vs) memset(vs, 0, sizeof(*vs));
}

void variable_define(VariableState* vs, const char* name, const char* type, const char* scope, int mutable_flag) {
    if (!vs || !variable_fits(name, sizeof(vs->current.name)) ||
        !variable_fits(type, sizeof(vs->current.type)) ||
        !variable_fits(scope, sizeof(vs->current.scope)) ||
        (mutable_flag != 0 && mutable_flag != 1)) {
        return;
    }
    memset(&vs->current, 0, sizeof(vs->current));
    safe_strcpy(vs->current.name, name, sizeof(vs->current.name));
    safe_strcpy(vs->current.type, type, sizeof(vs->current.type));
    safe_strcpy(vs->current.scope, scope, sizeof(vs->current.scope));
    vs->current.mutable_flag = mutable_flag;
}

void variable_set_value(VariableState* vs, const char* value) {
    if (!vs || !vs->current.name[0] || !value ||
        strlen(value) >= sizeof(vs->current.value)) {
        return;
    }
    memset(vs->current.value, 0, sizeof(vs->current.value));
    safe_strcpy(vs->current.value, value, sizeof(vs->current.value));
    vs->current.initialized = 1;
}

const VariableDescriptor* variable_descriptor(VariableState* vs) {
    if (!vs || !vs->current.name[0]) return NULL;
    return &vs->current;
}

int variable_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(VariableReportMsg)) {
        return -1;
    }
    VariableReportMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    if (!variable_padded_field(payload.name, sizeof(payload.name), 0) ||
        !variable_padded_field(payload.type, sizeof(payload.type), 0) ||
        !variable_padded_field(payload.value, sizeof(payload.value), 1) ||
        !variable_padded_field(payload.scope, sizeof(payload.scope), 0) ||
        (payload.mutable_flag != 0 && payload.mutable_flag != 1) ||
        (payload.initialized != 0 && payload.initialized != 1) ||
        (!payload.initialized && payload.value[0] != '\0')) {
        return -1;
    }
    memset(&state.current, 0, sizeof(state.current));
    safe_strcpy(state.current.name, payload.name, sizeof(state.current.name));
    safe_strcpy(state.current.type, payload.type, sizeof(state.current.type));
    safe_strcpy(state.current.value, payload.value, sizeof(state.current.value));
    safe_strcpy(state.current.scope, payload.scope, sizeof(state.current.scope));
    state.current.mutable_flag = payload.mutable_flag;
    state.current.initialized = payload.initialized;
    return 0;
}

VariableState* variable_module_state(void) {
    return &state;
}

Module* variable_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "variable", &state, variable_init, variable_run, variable_cleanup);
    }
    return &m;
}
