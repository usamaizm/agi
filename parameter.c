#include "parameter.h"
#include "memory_safety.h"
#include <string.h>

static ParameterState state = {0};

/* Text NUL-terminated within the field, zero-padded past
 * the NUL; empty only where allow_empty. */
static int parameter_padded_field(const char* field, size_t size,
                                  int allow_empty) {
    size_t i = 0;
    while (i < size && field[i] != '\0') i++;
    if (i == size || (i == 0 && !allow_empty)) return 0;
    for (i++; i < size; i++) {
        if (field[i] != '\0') return 0;
    }
    return 1;
}

static int parameter_fits(const char* text, size_t size) {
    return text && text[0] != '\0' && strlen(text) < size;
}

void parameter_init(void* state_ptr) {
    ParameterState* ps = (ParameterState*)state_ptr;
    if (ps) memset(ps, 0, sizeof(*ps));
}

void parameter_run(void* state_ptr) {
    /* Ticking moves no position or flag. */
    (void)state_ptr;
}

void parameter_cleanup(void* state_ptr) {
    ParameterState* ps = (ParameterState*)state_ptr;
    if (ps) memset(ps, 0, sizeof(*ps));
}

void parameter_define(ParameterState* ps, const char* name, const char* type_name, int position) {
    if (!ps || !parameter_fits(name, sizeof(ps->current.name)) ||
        !parameter_fits(type_name, sizeof(ps->current.type_name)) ||
        position < 0) {
        return;
    }
    memset(&ps->current, 0, sizeof(ps->current));
    safe_strcpy(ps->current.name, name, sizeof(ps->current.name));
    safe_strcpy(ps->current.type_name, type_name, sizeof(ps->current.type_name));
    ps->current.position = position;
    ps->initialized = 1;
}

void parameter_set_required(ParameterState* ps, int required) {
    if (!ps || !ps->initialized ||
        (required != 0 && required != 1)) {
        return;
    }
    ps->current.required = required;
}

const ParameterDescriptor* parameter_descriptor(ParameterState* ps) {
    if (!ps || !ps->initialized) return NULL;
    return &ps->current;
}

int parameter_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(ParameterReportMsg)) {
        return -1;
    }
    ParameterReportMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    if (!parameter_padded_field(payload.name, sizeof(payload.name), 0) ||
        !parameter_padded_field(payload.type_name,
                                sizeof(payload.type_name), 0) ||
        payload.position < 0 ||
        (payload.required != 0 && payload.required != 1)) {
        return -1;
    }
    memset(&state.current, 0, sizeof(state.current));
    safe_strcpy(state.current.name, payload.name, sizeof(state.current.name));
    safe_strcpy(state.current.type_name, payload.type_name, sizeof(state.current.type_name));
    state.current.position = payload.position;
    state.current.required = payload.required;
    state.initialized = 1;
    return 0;
}

ParameterState* parameter_module_state(void) {
    return &state;
}

Module* parameter_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "parameter", &state, parameter_init, parameter_run, parameter_cleanup);
    }
    return &m;
}
