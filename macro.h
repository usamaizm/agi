#ifndef MACRO_H
#define MACRO_H

#include "module.h"

typedef struct {
    char name[64];
    char params[256];
    char body[512];
    int expansion_count;
    int is_defined;
} MacroState;

void macro_define(MacroState* ms, const char* name, const char* params, const char* body);
void macro_expand(MacroState* ms, const char* args, char* out, int max_out);
void macro_undef(MacroState* ms);

void macro_init(void* state);
void macro_run(void* state);
void macro_cleanup(void* state);

MacroState* macro_module_state(void);
Module* macro_module(void);

#endif
