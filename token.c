#include "token.h"
#include <stdio.h>
#include <string.h>

void token_init(void* state) {
    TokenState* ts = (TokenState*)state;
    ts->t.text[0] = '\0';
    ts->t.type = 0;
    ts->t.position = 0;
    ts->t.weight = 0.0f;
    ts->token_id = 0;
    ts->usage_count = 0;
}

void token_run(void* state) {
    TokenState* ts = (TokenState*)state;
    printf("[token] id=%d text='%s' type=%d weight=%.2f used=%d\n",
           ts->token_id, ts->t.text, ts->t.type, ts->t.weight, ts->usage_count);
}

void token_cleanup(void* state) {
    (void)state;
}

int token_set(TokenState* ts, const char* text, int type) {
    if (!ts || !text) return -1;
    ts->token_id++;
    ts->usage_count++;
    ts->t.type = type;
    ts->t.position = ts->token_id;
    ts->t.weight = 1.0f;
    strncpy(ts->t.text, text, MAX_TOKEN_TEXT - 1);
    ts->t.text[MAX_TOKEN_TEXT - 1] = '\0';
    return ts->token_id;
}

Token* token_get(TokenState* ts) {
    return ts ? &ts->t : NULL;
}

int token_usage(TokenState* ts) {
    return ts ? ts->usage_count : 0;
}

static TokenState token_state = {0};

TokenState* token_module_state(void) {
    return &token_state;
}

Module* token_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "token", &token_state,
                      token_init, token_run, token_cleanup);
    }
    return &m;
}
