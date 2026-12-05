#ifndef TOKEN_PASTE_H
#define TOKEN_PASTE_H

#include "module.h"

#define STRINGIFY(x) #x
#define TOKEN_PASTE(a, b) a ## b

#define MAKE_VAR(name) TOKEN_PASTE(var_, name)
#define MAKE_FN(name) TOKEN_PASTE(fn_, name)

typedef struct {
    int paste_count;
    int stringify_count;
    char last_stringified[128];
    int expanded_value;
} TokenPasteState;

void token_paste_init(void* state);
void token_paste_run(void* state);
void token_paste_cleanup(void* state);

const char* token_paste_stringify(int x);
int token_paste_combine(int a, int b);
int token_paste_count(TokenPasteState* ts);

TokenPasteState* token_paste_module_state(void);
Module* token_paste_module(void);

#endif
