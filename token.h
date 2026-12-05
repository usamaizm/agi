#ifndef TOKEN_H
#define TOKEN_H

#include "module.h"

#define MAX_TOKEN_TEXT 64

typedef struct {
    char text[MAX_TOKEN_TEXT];
    int type;
    int position;
    float weight;
} Token;

typedef struct {
    Token t;
    int token_id;
    int usage_count;
} TokenState;

void token_init(void* state);
void token_run(void* state);
void token_cleanup(void* state);

int token_set(TokenState* ts, const char* text, int type);
Token* token_get(TokenState* ts);
int token_usage(TokenState* ts);

TokenState* token_module_state(void);
Module* token_module(void);

#endif
