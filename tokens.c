#include "tokens.h"
#include <stdio.h>
#include <string.h>

void tokens_init(void* state) {
    TokensState* ts = (TokensState*)state;
    ts->count = 0;
    ts->total_processed = 0;
    ts->max_capacity = MAX_TOKENS;
    for (int i = 0; i < MAX_TOKENS; i++) {
        ts->tokens[i].text[0] = '\0';
        ts->tokens[i].type = 0;
        ts->tokens[i].position = 0;
        ts->tokens[i].weight = 0.0f;
    }
}

void tokens_run(void* state) {
    TokensState* ts = (TokensState*)state;
    printf("[tokens] %d tokens, %d processed total\n", ts->count, ts->total_processed);
    if (ts->count > 0) {
        printf("[tokens] first='%s' last='%s'\n",
               ts->tokens[0].text,
               ts->tokens[ts->count - 1].text);
    }
}

void tokens_cleanup(void* state) {
    (void)state;
}

int tokens_add(TokensState* ts, const char* text, int type) {
    if (!ts || !text || ts->count >= MAX_TOKENS) return -1;

    Token* t = &ts->tokens[ts->count++];
    strncpy(t->text, text, MAX_TOKEN_TEXT - 1);
    t->text[MAX_TOKEN_TEXT - 1] = '\0';
    t->type = type;
    t->position = ts->count;
    t->weight = 1.0f;
    ts->total_processed++;
    return ts->count - 1;
}

int tokens_count(TokensState* ts) {
    return ts ? ts->count : 0;
}

Token* tokens_get(TokensState* ts, int index) {
    if (!ts || index < 0 || index >= ts->count) return NULL;
    return &ts->tokens[index];
}

int tokens_find(TokensState* ts, const char* text) {
    if (!ts || !text) return -1;
    for (int i = 0; i < ts->count; i++) {
        if (strcmp(ts->tokens[i].text, text) == 0) return i;
    }
    return -1;
}

void tokens_clear(TokensState* ts) {
    if (!ts) return;
    ts->count = 0;
}

static TokensState tokens_state = {0};

TokensState* tokens_module_state(void) {
    return &tokens_state;
}

Module* tokens_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "tokens", &tokens_state,
                      tokens_init, tokens_run, tokens_cleanup);
    }
    return &m;
}
