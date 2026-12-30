#include "symbol.h"
#include "memory_safety.h"
#include <string.h>

static SymbolState state = {0};

/* Text NUL-terminated within the field, zero-padded past
 * the NUL; empty only where allow_empty. */
static int symbol_padded_field(const char* field, size_t size,
                               int allow_empty) {
    size_t i = 0;
    while (i < size && field[i] != '\0') i++;
    if (i == size || (i == 0 && !allow_empty)) return 0;
    for (i++; i < size; i++) {
        if (field[i] != '\0') return 0;
    }
    return 1;
}

static int symbol_fits(const char* text, size_t size) {
    return text && text[0] != '\0' && strlen(text) < size;
}

void symbol_init(void* state_ptr) {
    SymbolState* ss = (SymbolState*)state_ptr;
    if (ss) memset(ss, 0, sizeof(*ss));
}

void symbol_run(void* state_ptr) {
    /* Ticking exports and resolves nothing. */
    (void)state_ptr;
}

void symbol_cleanup(void* state_ptr) {
    SymbolState* ss = (SymbolState*)state_ptr;
    if (ss) memset(ss, 0, sizeof(*ss));
}

void symbol_define(SymbolState* ss, const char* name, const char* kind, const char* owner_module) {
    if (!ss || !symbol_fits(name, sizeof(ss->current.name)) ||
        !symbol_fits(kind, sizeof(ss->current.kind)) ||
        !symbol_fits(owner_module, sizeof(ss->current.owner_module))) {
        return;
    }
    memset(&ss->current, 0, sizeof(ss->current));
    safe_strcpy(ss->current.name, name, sizeof(ss->current.name));
    safe_strcpy(ss->current.kind, kind, sizeof(ss->current.kind));
    safe_strcpy(ss->current.owner_module, owner_module, sizeof(ss->current.owner_module));
    ss->initialized = 1;
}

void symbol_set_exported(SymbolState* ss, int exported) {
    if (!ss || !ss->initialized ||
        (exported != 0 && exported != 1)) {
        return;
    }
    ss->current.exported = exported;
}

void symbol_set_resolved(SymbolState* ss, int resolved) {
    if (!ss || !ss->initialized ||
        (resolved != 0 && resolved != 1)) {
        return;
    }
    ss->current.resolved = resolved;
}

const SymbolDescriptor* symbol_descriptor(SymbolState* ss) {
    if (!ss || !ss->initialized) return NULL;
    return &ss->current;
}

int symbol_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(SymbolReportMsg)) {
        return -1;
    }
    SymbolReportMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    if (!symbol_padded_field(payload.name, sizeof(payload.name), 0) ||
        !symbol_padded_field(payload.kind, sizeof(payload.kind), 0) ||
        !symbol_padded_field(payload.owner_module,
                             sizeof(payload.owner_module), 0) ||
        (payload.exported != 0 && payload.exported != 1) ||
        (payload.resolved != 0 && payload.resolved != 1)) {
        return -1;
    }
    memset(&state.current, 0, sizeof(state.current));
    safe_strcpy(state.current.name, payload.name, sizeof(state.current.name));
    safe_strcpy(state.current.kind, payload.kind, sizeof(state.current.kind));
    safe_strcpy(state.current.owner_module, payload.owner_module, sizeof(state.current.owner_module));
    state.current.exported = payload.exported;
    state.current.resolved = payload.resolved;
    state.initialized = 1;
    return 0;
}

SymbolState* symbol_module_state(void) {
    return &state;
}

Module* symbol_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "symbol", &state, symbol_init, symbol_run, symbol_cleanup);
    }
    return &m;
}
