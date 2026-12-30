#include "namespace.h"
#include "memory_safety.h"
#include <string.h>

static NamespaceState state = {0};

/* Text NUL-terminated within the field, zero-padded past
 * the NUL; empty only where allow_empty. */
static int namespace_padded_field(const char* field, size_t size,
                                  int allow_empty) {
    size_t i = 0;
    while (i < size && field[i] != '\0') i++;
    if (i == size || (i == 0 && !allow_empty)) return 0;
    for (i++; i < size; i++) {
        if (field[i] != '\0') return 0;
    }
    return 1;
}

static int namespace_fits(const char* text, size_t size, int allow_empty) {
    return text && (allow_empty || text[0] != '\0') &&
           strlen(text) < size;
}

void namespace_init(void* state_ptr) {
    NamespaceState* ns = (NamespaceState*)state_ptr;
    if (ns) memset(ns, 0, sizeof(*ns));
}

void namespace_run(void* state_ptr) {
    /* Ticking activates nothing and moves no count. */
    (void)state_ptr;
}

void namespace_cleanup(void* state_ptr) {
    NamespaceState* ns = (NamespaceState*)state_ptr;
    if (ns) memset(ns, 0, sizeof(*ns));
}

void namespace_define(NamespaceState* ns, const char* name, const char* parent) {
    if (!ns || !namespace_fits(name, sizeof(ns->current.name), 0) ||
        (parent && !namespace_fits(parent, sizeof(ns->current.parent), 1))) {
        return;
    }
    memset(&ns->current, 0, sizeof(ns->current));
    safe_strcpy(ns->current.name, name, sizeof(ns->current.name));
    if (parent) safe_strcpy(ns->current.parent, parent, sizeof(ns->current.parent));
    ns->initialized = 1;
}

void namespace_set_symbol_count(NamespaceState* ns, int symbol_count) {
    if (!ns || !ns->initialized || symbol_count < 0) return;
    ns->current.symbol_count = symbol_count;
}

const NamespaceDescriptor* namespace_descriptor(NamespaceState* ns) {
    if (!ns || !ns->initialized) return NULL;
    return &ns->current;
}

int namespace_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(NamespaceReportMsg)) {
        return -1;
    }
    NamespaceReportMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    if (!namespace_padded_field(payload.name, sizeof(payload.name), 0) ||
        !namespace_padded_field(payload.parent, sizeof(payload.parent), 1) ||
        payload.symbol_count < 0 ||
        (payload.active != 0 && payload.active != 1)) {
        return -1;
    }
    memset(&state.current, 0, sizeof(state.current));
    safe_strcpy(state.current.name, payload.name, sizeof(state.current.name));
    safe_strcpy(state.current.parent, payload.parent, sizeof(state.current.parent));
    state.current.symbol_count = payload.symbol_count;
    state.current.active = payload.active;
    state.initialized = 1;
    return 0;
}

NamespaceState* namespace_module_state(void) {
    return &state;
}

Module* namespace_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "namespace", &state, namespace_init, namespace_run, namespace_cleanup);
    }
    return &m;
}
