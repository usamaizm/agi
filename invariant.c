#include "invariant.h"
#include "memory_safety.h"
#include <string.h>

static InvariantState state = {0};

/* Text NUL-terminated within the field, zero-padded past
 * the NUL; empty only where allow_empty. */
static int invariant_padded_field(const char* field, size_t size,
                                  int allow_empty) {
    size_t i = 0;
    while (i < size && field[i] != '\0') i++;
    if (i == size || (i == 0 && !allow_empty)) return 0;
    for (i++; i < size; i++) {
        if (field[i] != '\0') return 0;
    }
    return 1;
}

static int invariant_fits(const char* text, size_t size) {
    return text && text[0] != '\0' && strlen(text) < size;
}

void invariant_init(void* state_ptr) {
    InvariantState* is = (InvariantState*)state_ptr;
    if (is) memset(is, 0, sizeof(*is));
}

void invariant_run(void* state_ptr) {
    /* Ticking satisfies nothing. */
    (void)state_ptr;
}

void invariant_cleanup(void* state_ptr) {
    InvariantState* is = (InvariantState*)state_ptr;
    if (is) memset(is, 0, sizeof(*is));
}

void invariant_define(InvariantState* is, const char* name, const char* rule, int severity) {
    if (!is || !invariant_fits(name, sizeof(is->current.name)) ||
        !invariant_fits(rule, sizeof(is->current.rule)) ||
        severity < 0) {
        return;
    }
    memset(&is->current, 0, sizeof(is->current));
    safe_strcpy(is->current.name, name, sizeof(is->current.name));
    safe_strcpy(is->current.rule, rule, sizeof(is->current.rule));
    is->current.severity = severity;
    is->initialized = 1;
}

void invariant_set_satisfied(InvariantState* is, int satisfied) {
    if (!is || !is->initialized ||
        (satisfied != 0 && satisfied != 1)) {
        return;
    }
    is->current.satisfied = satisfied;
}

const InvariantDescriptor* invariant_descriptor(InvariantState* is) {
    if (!is || !is->initialized) return NULL;
    return &is->current;
}

int invariant_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(InvariantReportMsg)) {
        return -1;
    }
    InvariantReportMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    if (!invariant_padded_field(payload.name, sizeof(payload.name), 0) ||
        !invariant_padded_field(payload.rule, sizeof(payload.rule), 0) ||
        payload.severity < 0 ||
        (payload.satisfied != 0 && payload.satisfied != 1)) {
        return -1;
    }
    memset(&state.current, 0, sizeof(state.current));
    safe_strcpy(state.current.name, payload.name, sizeof(state.current.name));
    safe_strcpy(state.current.rule, payload.rule, sizeof(state.current.rule));
    state.current.severity = payload.severity;
    state.current.satisfied = payload.satisfied;
    state.initialized = 1;
    return 0;
}

InvariantState* invariant_module_state(void) {
    return &state;
}

Module* invariant_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "invariant", &state, invariant_init, invariant_run, invariant_cleanup);
    }
    return &m;
}
