#include "token_paste.h"

#include <limits.h>
#include <stdio.h>
#include <string.h>

int MAKE_VAR(42) = 4242;
int MAKE_VAR(99) = 9999;

static TokenPasteState state = {0};

void token_paste_init(void* state_) {
    TokenPasteState* ts = (TokenPasteState*)state_;
    if (!ts) return;
    memset(ts, 0, sizeof(TokenPasteState));
}

void token_paste_run(void* state_) {
    /* Ticking pastes and stringifies nothing; the demo
     * var_42/var_99 walk is removed. */
    (void)state_;
}

void token_paste_cleanup(void* state_) {
    token_paste_init(state_);
}

const char* token_paste_stringify(int x) {
    static char buf[32];
    snprintf(buf, sizeof(buf), "%d", x);
    return buf;
}

int token_paste_combine(int a, int b) {
    int64_t sum = (int64_t)a + (int64_t)b;
    if (sum > INT_MAX) return INT_MAX;
    if (sum < INT_MIN) return INT_MIN;
    return (int)sum;
}

int token_paste_count(TokenPasteState* ts) {
    return ts ? ts->paste_count : -1;
}

static int valid_last(const char* text, size_t size,
                      int stringify_count) {
    size_t i = 0;
    while (i < size && text[i] != '\0') i++;
    if (i == size) return 0;
    if ((stringify_count > 0) != (i > 0)) return 0;
    for (i++; i < size; i++) {
        if (text[i] != '\0') return 0;
    }
    return 1;
}

int token_paste_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(TokenPasteReportMsg)) {
        return -1;
    }
    TokenPasteReportMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    if (payload.paste_count < 0 || payload.stringify_count < 0 ||
        (payload.paste_count == 0 &&
         payload.stringify_count == 0 &&
         payload.expanded_value != 0) ||
        !valid_last(payload.last_stringified,
                    sizeof(payload.last_stringified),
                    payload.stringify_count)) {
        return -1;
    }
    state.paste_count = payload.paste_count;
    state.stringify_count = payload.stringify_count;
    state.expanded_value = payload.expanded_value;
    memcpy(state.last_stringified, payload.last_stringified,
           sizeof(state.last_stringified));
    return 0;
}

TokenPasteState* token_paste_module_state(void) {
    return &state;
}

Module* token_paste_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "token_paste", &state,
                      token_paste_init, token_paste_run,
                      token_paste_cleanup);
    }
    return &m;
}
