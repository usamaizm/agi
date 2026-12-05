#include "symbol.h"
#include <string.h>
#include "context.h"

static SymbolState state = {0};

void symbol_init(void* state_ptr) {
    SymbolState* ss = (SymbolState*)state_ptr;
    if (!ss) return;
    memset(ss, 0, sizeof(SymbolState));
}

void symbol_run(void* state_ptr) {
    SymbolState* ss = (SymbolState*)state_ptr;
    if (!ss) return;
    if (ss->initialized && ss->current.resolved) {
        context_add_reward(0.1f, 0);
    }
}

void symbol_cleanup(void* state_ptr) {
    (void)state_ptr;
}

void symbol_define(SymbolState* ss, const char* name, const char* kind, const char* owner_module) {
    if (!ss || !name || !kind || !owner_module) return;
    strncpy(ss->current.name, name, sizeof(ss->current.name) - 1);
    ss->current.name[sizeof(ss->current.name) - 1] = '\0';
    strncpy(ss->current.kind, kind, sizeof(ss->current.kind) - 1);
    ss->current.kind[sizeof(ss->current.kind) - 1] = '\0';
    strncpy(ss->current.owner_module, owner_module, sizeof(ss->current.owner_module) - 1);
    ss->current.owner_module[sizeof(ss->current.owner_module) - 1] = '\0';
    ss->initialized = 1;
}

void symbol_set_exported(SymbolState* ss, int exported) {
    if (!ss) return;
    ss->current.exported = exported ? 1 : 0;
}

void symbol_set_resolved(SymbolState* ss, int resolved) {
    if (!ss) return;
    ss->current.resolved = resolved ? 1 : 0;
}

const SymbolDescriptor* symbol_descriptor(SymbolState* ss) {
    if (!ss || !ss->initialized) return NULL;
    return &ss->current;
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
