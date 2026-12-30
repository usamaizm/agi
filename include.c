#include "include.h"
#include "memory_safety.h"
#include <string.h>

static IncludeState state = {0};

/* Nonempty text filling the field, zero-padded past the NUL. */
static int include_padded_field(const char* field, size_t size) {
    size_t i = 0;
    while (i < size && field[i] != '\0') i++;
    if (i == 0 || i == size) return 0;
    for (i++; i < size; i++) {
        if (field[i] != '\0') return 0;
    }
    return 1;
}

static int include_fits(const char* text, size_t size) {
    return text && text[0] != '\0' && strlen(text) < size;
}

void include_init(void* state_ptr) {
    IncludeState* is = (IncludeState*)state_ptr;
    if (is) memset(is, 0, sizeof(*is));
}

void include_run(void* state_ptr) {
    /* Ticking resolves nothing and reports no edge. */
    (void)state_ptr;
}

void include_cleanup(void* state_ptr) {
    IncludeState* is = (IncludeState*)state_ptr;
    if (is) memset(is, 0, sizeof(*is));
}

void include_define(IncludeState* is, const char* source_file, const char* included_file, int system_include) {
    if (!is || !include_fits(source_file, sizeof(is->current.source_file)) ||
        !include_fits(included_file, sizeof(is->current.included_file)) ||
        (system_include != 0 && system_include != 1)) {
        return;
    }
    memset(&is->current, 0, sizeof(is->current));
    safe_strcpy(is->current.source_file, source_file, sizeof(is->current.source_file));
    safe_strcpy(is->current.included_file, included_file, sizeof(is->current.included_file));
    is->current.system_include = system_include;
    is->initialized = 1;
}

void include_set_resolved(IncludeState* is, int resolved) {
    if (!is || !is->initialized || (resolved != 0 && resolved != 1)) return;
    is->current.resolved = resolved;
}

const IncludeDescriptor* include_descriptor(IncludeState* is) {
    if (!is || !is->initialized) return NULL;
    return &is->current;
}

int include_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(IncludeReportMsg)) {
        return -1;
    }
    IncludeReportMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    if (!include_padded_field(payload.source_file,
                              sizeof(payload.source_file)) ||
        !include_padded_field(payload.included_file,
                              sizeof(payload.included_file)) ||
        (payload.system_include != 0 && payload.system_include != 1) ||
        (payload.resolved != 0 && payload.resolved != 1)) {
        return -1;
    }
    memset(&state.current, 0, sizeof(state.current));
    safe_strcpy(state.current.source_file, payload.source_file, sizeof(state.current.source_file));
    safe_strcpy(state.current.included_file, payload.included_file,
                sizeof(state.current.included_file));
    state.current.system_include = payload.system_include;
    state.current.resolved = payload.resolved;
    state.initialized = 1;
    return 0;
}

IncludeState* include_module_state(void) {
    return &state;
}

Module* include_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "include", &state, include_init, include_run, include_cleanup);
    }
    return &m;
}
