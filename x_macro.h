#ifndef X_MACRO_H
#define X_MACRO_H

#include "module.h"

#define MAX_GENERATED_ENTRIES 32
#define MAX_ENTRY_TEXT 128

typedef struct {
    char entries[MAX_GENERATED_ENTRIES][MAX_ENTRY_TEXT];
    int entry_count;
    int expansion_count;
    char current_macro[64];
    char current_list[512];
} XMacroState;

void x_macro_init(void* state);
void x_macro_run(void* state);
void x_macro_cleanup(void* state);

int x_macro_define(XMacroState* xs, const char* macro_name, const char* entries[], int count);
int x_macro_expand(XMacroState* xs, const char* args, char* out, int max_out);
int x_macro_count(XMacroState* xs);

XMacroState* x_macro_module_state(void);
Module* x_macro_module(void);

#endif
