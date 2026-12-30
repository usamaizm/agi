#include "tokens.h"
#include "memory_safety.h"
#include <limits.h>
#include <math.h>
#include <string.h>

static TokensState tokens_state = {0};

static int tokens_padded_field(const char* field, size_t size) {
    size_t i = 0;
    while (i < size && field[i] != '\0') i++;
    if (i == size || i == 0) return 0;
    for (i++; i < size; i++) {
        if (field[i] != '\0') return 0;
    }
    return 1;
}

void tokens_init(void* state) {
    TokensState* ts = (TokensState*)state;
    if (!ts) return;
    memset(ts, 0, sizeof(TokensState));
    ts->max_capacity = MAX_TOKENS;
}

void tokens_run(void* state) {
    /* Ticking processes nothing. */
    (void)state;
}

void tokens_cleanup(void* state) {
    if (state) memset(state, 0, sizeof(TokensState));
}

int tokens_add(TokensState* ts, const char* text, int type) {
    if (!ts || !text || text[0] == '\0' ||
        strlen(text) >= MAX_TOKEN_TEXT || type < 0 ||
        ts->count < 0 || ts->count >= MAX_TOKENS) {
        return -1;
    }
    Token* t = &ts->tokens[ts->count];
    memset(t, 0, sizeof(*t));
    safe_strcpy(t->text, text, sizeof(t->text));
    t->type = type;
    /* Position and weight are unreported, never invented. */
    t->position = 0;
    t->weight = 0.0f;
    if (ts->total_processed < INT_MAX) ts->total_processed++;
    return ts->count++;
}

int tokens_count(TokensState* ts) {
    return ts ? ts->count : 0;
}

Token* tokens_get(TokensState* ts, int index) {
    if (!ts || index < 0 || index >= ts->count ||
        ts->count > MAX_TOKENS) {
        return NULL;
    }
    return &ts->tokens[index];
}

int tokens_find(TokensState* ts, const char* text) {
    if (!ts || !text || ts->count < 0 ||
        ts->count > MAX_TOKENS) {
        return -1;
    }
    for (int i = 0; i < ts->count; i++) {
        if (strcmp(ts->tokens[i].text, text) == 0) return i;
    }
    return -1;
}

void tokens_clear(TokensState* ts) {
    if (!ts) return;
    memset(ts->tokens, 0, sizeof(ts->tokens));
    ts->count = 0;
}

int tokens_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(TokenReportMsg)) {
        return -1;
    }
    TokenReportMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    if (!tokens_padded_field(payload.text, sizeof(payload.text)) ||
        payload.type < 0 || payload.position < 0 ||
        !isfinite(payload.weight) || payload.weight < 0.0f ||
        payload.token_id <= 0 || payload.usage_count < 0 ||
        tokens_state.count < 0 ||
        tokens_state.count >= MAX_TOKENS) {
        return -1;
    }
    for (int i = 0; i < tokens_state.count; i++) {
        const Token* t = &tokens_state.tokens[i];
        if (strcmp(t->text, payload.text) == 0 &&
            t->type == payload.type &&
            t->position == payload.position &&
            t->weight == payload.weight) {
            return -1;
        }
    }
    Token* t = &tokens_state.tokens[tokens_state.count];
    memset(t, 0, sizeof(*t));
    safe_strcpy(t->text, payload.text, sizeof(t->text));
    t->type = payload.type;
    t->position = payload.position;
    t->weight = payload.weight;
    tokens_state.count++;
    if (tokens_state.total_processed < INT_MAX) {
        tokens_state.total_processed++;
    }
    return 0;
}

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
