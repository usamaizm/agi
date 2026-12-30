#include "token.h"
#include "memory_safety.h"
#include <limits.h>
#include <math.h>
#include <string.h>

static TokenState token_state = {0};

/* Text NUL-terminated within the field and zero-padded
 * past the NUL; empty is allowed only when allow_empty. */
static int token_padded_field(const char* field, size_t size,
                              int allow_empty) {
    size_t i = 0;
    while (i < size && field[i] != '\0') i++;
    if (i == size || (i == 0 && !allow_empty)) return 0;
    for (i++; i < size; i++) {
        if (field[i] != '\0') return 0;
    }
    return 1;
}

static int token_report_valid(const TokenReportMsg* m) {
    if (!token_padded_field(m->text, sizeof(m->text), 1) ||
        m->type < 0 || m->position < 0 ||
        !isfinite(m->weight) || m->weight < 0.0f ||
        m->token_id < 0 || m->usage_count < 0) {
        return 0;
    }
    if (m->token_id == 0) {
        /* An empty report carries nothing. */
        return m->text[0] == '\0' && m->type == 0 &&
               m->position == 0 && m->weight == 0.0f &&
               m->usage_count == 0;
    }
    return m->text[0] != '\0';
}

void token_init(void* state) {
    if (state) memset(state, 0, sizeof(TokenState));
}

void token_run(void* state) {
    /* Ticking tokenizes nothing. */
    (void)state;
}

void token_cleanup(void* state) {
    if (state) memset(state, 0, sizeof(TokenState));
}

int token_set(TokenState* ts, const char* text, int type) {
    if (!ts || !text || text[0] == '\0' ||
        strlen(text) >= MAX_TOKEN_TEXT || type < 0 ||
        ts->token_id < 0 || ts->token_id >= INT_MAX) {
        return -1;
    }
    memset(&ts->t, 0, sizeof(ts->t));
    safe_strcpy(ts->t.text, text, sizeof(ts->t.text));
    ts->t.type = type;
    /* Position and weight are unreported, never invented. */
    ts->t.position = 0;
    ts->t.weight = 0.0f;
    ts->token_id++;
    return ts->token_id;
}

Token* token_get(TokenState* ts) {
    return ts ? &ts->t : NULL;
}

int token_usage(TokenState* ts) {
    return ts ? ts->usage_count : 0;
}

int token_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(TokenReportMsg)) {
        return -1;
    }
    TokenReportMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    if (!token_report_valid(&payload)) return -1;
    memset(&token_state, 0, sizeof(token_state));
    safe_strcpy(token_state.t.text, payload.text, sizeof(token_state.t.text));
    token_state.t.type = payload.type;
    token_state.t.position = payload.position;
    token_state.t.weight = payload.weight;
    token_state.token_id = payload.token_id;
    token_state.usage_count = payload.usage_count;
    return 0;
}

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
