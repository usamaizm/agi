#ifndef SYMBOLS_H
#define SYMBOLS_H

#include "symbol.h"

#define SYMBOLS_MAX 512

typedef struct {
    SymbolDescriptor entries[SYMBOLS_MAX];
    int symbol_count;
    int unresolved_count;
} SymbolsState;

void symbols_init(void* state);
void symbols_run(void* state);
void symbols_cleanup(void* state);

int symbols_add(SymbolsState* ss, const SymbolDescriptor* descriptor);
const SymbolDescriptor* symbols_find(SymbolsState* ss, const char* name);
int symbols_set_resolved(SymbolsState* ss, const char* name, int resolved);
int symbols_count(SymbolsState* ss);

SymbolsState* symbols_module_state(void);
Module* symbols_module(void);

#endif
