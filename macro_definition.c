#include "macro_definition.h"
#include "memory_safety.h"
#include <string.h>

static MacroDefinitionState state = {0};

/* Text NUL-terminated within the field, zero-padded past
 * the NUL; empty only where allow_empty. */
static int macro_definition_padded_field(const char* field, size_t size,
                                         int allow_empty) {
    size_t i = 0;
    while (i < size && field[i] != '\0') i++;
    if (i == size || (i == 0 && !allow_empty)) return 0;
    for (i++; i < size; i++) {
        if (field[i] != '\0') return 0;
    }
    return 1;
}

static int macro_definition_fits(const char* text, size_t size,
                                 int allow_empty) {
    return text && (allow_empty || text[0] != '\0') &&
           strlen(text) < size;
}

static int macro_definition_shape_valid(int function_like,
                                        int parameter_count) {
    return (function_like == 0 || function_like == 1) &&
           parameter_count >= 0 &&
           (function_like == 1 || parameter_count == 0);
}

void macro_definition_init(void* state_ptr) {
    MacroDefinitionState* md = (MacroDefinitionState*)state_ptr;
    if (md) memset(md, 0, sizeof(*md));
}

void macro_definition_run(void* state_ptr) {
    /* Ticking defines no macro and expands nothing. */
    (void)state_ptr;
}

void macro_definition_cleanup(void* state_ptr) {
    MacroDefinitionState* md = (MacroDefinitionState*)state_ptr;
    if (md) memset(md, 0, sizeof(*md));
}

void macro_definition_define(MacroDefinitionState* md, const char* name, const char* value) {
    if (!md || !macro_definition_fits(name, sizeof(md->current.name), 0) ||
        !macro_definition_fits(value, sizeof(md->current.value), 1)) {
        return;
    }
    memset(&md->current, 0, sizeof(md->current));
    safe_strcpy(md->current.name, name, sizeof(md->current.name));
    safe_strcpy(md->current.value, value, sizeof(md->current.value));
    md->initialized = 1;
}

void macro_definition_set_function_like(MacroDefinitionState* md, int function_like, int parameter_count) {
    if (!md || !md->initialized ||
        !macro_definition_shape_valid(function_like, parameter_count)) {
        return;
    }
    md->current.function_like = function_like;
    md->current.parameter_count = parameter_count;
}

const MacroDefinitionDescriptor* macro_definition_descriptor(MacroDefinitionState* md) {
    if (!md || !md->initialized) return NULL;
    return &md->current;
}

int macro_definition_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(MacroDefinitionReportMsg)) {
        return -1;
    }
    MacroDefinitionReportMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    if (!macro_definition_padded_field(payload.name,
                                       sizeof(payload.name), 0) ||
        !macro_definition_padded_field(payload.value,
                                       sizeof(payload.value), 1) ||
        !macro_definition_shape_valid(payload.function_like,
                                      payload.parameter_count)) {
        return -1;
    }
    memset(&state.current, 0, sizeof(state.current));
    safe_strcpy(state.current.name, payload.name, sizeof(state.current.name));
    safe_strcpy(state.current.value, payload.value, sizeof(state.current.value));
    state.current.function_like = payload.function_like;
    state.current.parameter_count = payload.parameter_count;
    state.initialized = 1;
    return 0;
}

MacroDefinitionState* macro_definition_module_state(void) {
    return &state;
}

Module* macro_definition_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "macro_definition", &state, macro_definition_init, macro_definition_run, macro_definition_cleanup);
    }
    return &m;
}
