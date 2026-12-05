#ifndef TOKENS_H
#define TOKENS_H

#include "module.h"
#include "token.h"

#ifndef MAX_TOKENS
#define MAX_TOKENS 128
#endif

typedef struct {
    Token tokens[MAX_TOKENS];
    int count;
    int total_processed;
    int max_capacity;
} TokensState;

void tokens_init(void* state);
void tokens_run(void* state);
void tokens_cleanup(void* state);

int tokens_add(TokensState* ts, const char* text, int type);
int tokens_count(TokensState* ts);
Token* tokens_get(TokensState* ts, int index);
int tokens_find(TokensState* ts, const char* text);
void tokens_clear(TokensState* ts);

TokensState* tokens_module_state(void);
Module* tokens_module(void);

#endif
