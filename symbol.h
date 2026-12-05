#ifndef SYMBOL_H
#define SYMBOL_H

#include "module.h"

#define SYMBOL_NAME_MAX 64
#define SYMBOL_KIND_MAX 32

typedef struct {
    char name[SYMBOL_NAME_MAX];
    char kind[SYMBOL_KIND_MAX];
    char owner_module[32];
    int exported;
    int resolved;
} SymbolDescriptor;

typedef struct {
    SymbolDescriptor current;
    int initialized;
} SymbolState;

void symbol_init(void* state);
void symbol_run(void* state);
void symbol_cleanup(void* state);

void symbol_define(SymbolState* ss, const char* name, const char* kind, const char* owner_module);
void symbol_set_exported(SymbolState* ss, int exported);
void symbol_set_resolved(SymbolState* ss, int resolved);
const SymbolDescriptor* symbol_descriptor(SymbolState* ss);

SymbolState* symbol_module_state(void);
Module* symbol_module(void);

#endif
