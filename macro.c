#include "macro.h"
#include <limits.h>
#include <string.h>

static MacroState macro_state = {0};

/* Text NUL-terminated within the field, zero-padded past
 * the NUL; empty only where allow_empty. */
static int macro_padded_field(const char* field, size_t size,
                              int allow_empty) {
    size_t i = 0;
    while (i < size && field[i] != '\0') i++;
    if (i == size || (i == 0 && !allow_empty)) return 0;
    for (i++; i < size; i++) {
        if (field[i] != '\0') return 0;
    }
    return 1;
}

static int macro_fits(const char* text, size_t size,
                      int allow_empty) {
    return text && (allow_empty || text[0] != '\0') &&
           strlen(text) < size;
}

void macro_init(void* state) {
    if (state) memset(state, 0, sizeof(MacroState));
}

void macro_run(void* state) {
    /* Ticking expands nothing. */
    (void)state;
}

void macro_cleanup(void* state) {
    if (state) memset(state, 0, sizeof(MacroState));
}

void macro_define(MacroState* ms, const char* name, const char* params, const char* body) {
    if (!ms ||
        !macro_fits(name, sizeof(ms->name), 0) ||
        (params && !macro_fits(params, sizeof(ms->params), 1)) ||
        !macro_fits(body, sizeof(ms->body), 1)) {
        return;
    }
    memset(ms, 0, sizeof(*ms));
    strcpy(ms->name, name);
    if (params) strcpy(ms->params, params);
    strcpy(ms->body, body);
    ms->is_defined = 1;
}

void macro_expand(MacroState* ms, const char* args, char* out, int max_out) {
    (void)args;
    if (!ms || !ms->is_defined || !out || max_out <= 0) return;
    if (strlen(ms->body) >= (size_t)max_out) return;
    strcpy(out, ms->body);
    if (ms->expansion_count < INT_MAX) ms->expansion_count++;
}

void macro_undef(MacroState* ms) {
    if (ms) memset(ms, 0, sizeof(*ms));
}

/* Shared with macros.c: one reported descriptor, exact.
 * An undefined report carries no name, params, body, or
 * expansions; a table entry must be defined. */
int macro_report_valid(const MacroReportMsg* payload,
                       int require_defined) {
    if (!payload ||
        (payload->is_defined != 0 && payload->is_defined != 1) ||
        payload->expansion_count < 0 ||
        !macro_padded_field(payload->name,
                            sizeof(payload->name),
                            !payload->is_defined) ||
        !macro_padded_field(payload->params,
                            sizeof(payload->params), 1) ||
        !macro_padded_field(payload->body,
                            sizeof(payload->body), 1)) {
        return 0;
    }
    if (require_defined && !payload->is_defined) return 0;
    if (!payload->is_defined &&
        (payload->name[0] != '\0' || payload->params[0] != '\0' ||
         payload->body[0] != '\0' || payload->expansion_count != 0)) {
        return 0;
    }
    return 1;
}

int macro_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(MacroReportMsg)) {
        return -1;
    }
    MacroReportMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    if (!macro_report_valid(&payload, 0)) return -1;
    memset(&macro_state, 0, sizeof(macro_state));
    strcpy(macro_state.name, payload.name);
    strcpy(macro_state.params, payload.params);
    strcpy(macro_state.body, payload.body);
    macro_state.expansion_count = payload.expansion_count;
    macro_state.is_defined = payload.is_defined;
    return 0;
}

MacroState* macro_module_state(void) {
    return &macro_state;
}

Module* macro_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "macro", &macro_state, macro_init, macro_run, macro_cleanup);
    }
    return &m;
}
