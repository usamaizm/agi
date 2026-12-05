#include "symbols.h"
#include <string.h>

static SymbolsState state = {0};

void symbols_init(void* state_ptr) {
    SymbolsState* ss = (SymbolsState*)state_ptr;
    if (!ss) return;
    memset(ss, 0, sizeof(SymbolsState));
}

void symbols_run(void* state_ptr) {
    SymbolsState* ss = (SymbolsState*)state_ptr;
    if (!ss) return;
    ss->unresolved_count = 0;
    for (int i = 0; i < ss->symbol_count; i++) {
        if (!ss->entries[i].resolved) ss->unresolved_count++;
    }
}

void symbols_cleanup(void* state_ptr) {
    (void)state_ptr;
}

int symbols_add(SymbolsState* ss, const SymbolDescriptor* descriptor) {
    if (!ss || !descriptor || ss->symbol_count >= SYMBOLS_MAX) return -1;
    for (int i = 0; i < ss->symbol_count; i++) {
        if (strcmp(ss->entries[i].name, descriptor->name) == 0) {
            ss->entries[i] = *descriptor;
            return i;
        }
    }
    ss->entries[ss->symbol_count] = *descriptor;
    return ss->symbol_count++;
}

const SymbolDescriptor* symbols_find(SymbolsState* ss, const char* name) {
    if (!ss || !name) return NULL;
    for (int i = 0; i < ss->symbol_count; i++) {
        if (strcmp(ss->entries[i].name, name) == 0) return &ss->entries[i];
    }
    return NULL;
}

int symbols_set_resolved(SymbolsState* ss, const char* name, int resolved) {
    if (!ss || !name) return -1;
    for (int i = 0; i < ss->symbol_count; i++) {
        if (strcmp(ss->entries[i].name, name) == 0) {
            ss->entries[i].resolved = resolved ? 1 : 0;
            return 0;
        }
    }
    return -1;
}

int symbols_count(SymbolsState* ss) {
    return ss ? ss->symbol_count : 0;
}

SymbolsState* symbols_module_state(void) {
    return &state;
}

Module* symbols_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "symbols", &state, symbols_init, symbols_run, symbols_cleanup);
    }
    return &m;
}
