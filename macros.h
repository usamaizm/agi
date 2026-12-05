#ifndef MACROS_H
#define MACROS_H

#include "macro.h"

#define MACRO_STRINGIFY(x) #x
#define MACRO_CONCAT(a, b) a ## b

#define MACROS_TABLE_MAX 64

typedef struct {
    MacroState table[MACROS_TABLE_MAX];
    int count;
    int last_lookup;
} MacrosState;

int macros_add(MacrosState* ms, const char* name, const char* params, const char* body);
MacroState* macros_lookup(MacrosState* ms, const char* name);
void macros_expand_all(MacrosState* ms, const char* input, char* out, int max_out);

void macros_init(void* state);
void macros_run(void* state);
void macros_cleanup(void* state);

MacrosState* macros_module_state(void);
Module* macros_module(void);

#endif
