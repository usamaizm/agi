#include "token_paste.h"
#include <stdio.h>
#include <string.h>

#define XSTR(a, b) TOKEN_PASTE(a, b)
#define STR(a) STRINGIFY(a)

int MAKE_VAR(42) = 4242;
int MAKE_VAR(99) = 9999;

void token_paste_init(void* state) {
    TokenPasteState* ts = (TokenPasteState*)state;
    ts->paste_count = 0;
    ts->stringify_count = 0;
    ts->last_stringified[0] = '\0';
    ts->expanded_value = 0;
}

void token_paste_run(void* state) {
    TokenPasteState* ts = (TokenPasteState*)state;

    ts->paste_count++;

    ts->expanded_value = MAKE_VAR(42);
    ts->stringify_count++;
    snprintf(ts->last_stringified, sizeof(ts->last_stringified),
             "var_42 = %d", ts->expanded_value);

    ts->paste_count++;
    int val99 = MAKE_VAR(99);
    ts->expanded_value += val99;

    printf("[token_paste] var_42=%d var_99=%d sum=%d\n",
           MAKE_VAR(42), MAKE_VAR(99), MAKE_VAR(42) + MAKE_VAR(99));
    printf("[token_paste] stringified: var_42 = \"%s\"\n", ts->last_stringified);
    printf("[token_paste] STRINGIFY(42) = \"%s\"\n", STRINGIFY(42));
}

void token_paste_cleanup(void* state) {
    (void)state;
}

const char* token_paste_stringify(int x) {
    static char buf[32];
    snprintf(buf, sizeof(buf), "%s(%d)", STRINGIFY(x), x);
    return buf;
}

int token_paste_combine(int a, int b) {
    return a + b;
}

int token_paste_count(TokenPasteState* ts) {
    return ts ? ts->paste_count : 0;
}

static TokenPasteState state = {0};

TokenPasteState* token_paste_module_state(void) {
    return &state;
}

Module* token_paste_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "token_paste", &state,
                      token_paste_init, token_paste_run, token_paste_cleanup);
    }
    return &m;
}
