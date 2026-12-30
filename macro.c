#include "macro.h"
#include "memory_safety.h"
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
    safe_strcpy(ms->name, name, sizeof(ms->name));
    if (params) safe_strcpy(ms->params, params, sizeof(ms->params));
    safe_strcpy(ms->body, body, sizeof(ms->body));
    ms->is_defined = 1;
}

void macro_expand(MacroState* ms, const char* args, char* out, int max_out) {
    (void)args;
    if (!ms || !ms->is_defined || !out || max_out <= 0) return;
    if (strlen(ms->body) >= (size_t)max_out) return;
    safe_strcpy(out, ms->body, (size_t)max_out);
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


static int macro_handle_command(const Message* msg) {
    if (!msg || msg->is_remote || msg->size != sizeof(MacroCmdMsg)) return -1;
    MacroCmdMsg p; memcpy(&p, msg->data, sizeof(p));
    if (p.magic != MACRO_CMD_MAGIC) return -1;
    if (p.op == MACRO_CMD_DEFINE) {
        if (!macro_padded_field(p.name,sizeof(p.name),0) || !macro_padded_field(p.params,sizeof(p.params),1) || !macro_padded_field(p.body,sizeof(p.body),1)) return -1;
        macro_define(&macro_state,p.name,p.params,p.body);
        return macro_state.is_defined && !strcmp(macro_state.name,p.name) ? 0 : -1;
    }
    if (p.op == MACRO_CMD_EXPAND) {
        if (!macro_state.is_defined) return -1;
        char out[512]; out[0]='\0'; int before = macro_state.expansion_count;
        macro_expand(&macro_state,NULL,out,(int)sizeof(out));
        return macro_state.expansion_count == before + 1 ? 0 : -1;
    }
    if (p.op == MACRO_CMD_UNDEF) {
        if (!macro_state.is_defined) return -1;
        macro_undef(&macro_state); return macro_state.is_defined ? -1 : 0;
    }
    if (p.op == MACRO_CMD_QUERY) {
        if (!macro_padded_field(p.name,sizeof(p.name),0)) return -1;
        return macro_state.is_defined && !strcmp(macro_state.name,p.name) ? 0 : -1;
    }
    return -1;
}
int macro_handle_message(const Message* msg) {
    if (msg && msg->type == MSG_REQUEST) return macro_handle_command(msg);
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(MacroReportMsg)) {
        return -1;
    }
    MacroReportMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    if (!macro_report_valid(&payload, 0)) return -1;
    memset(&macro_state, 0, sizeof(macro_state));
    safe_strcpy(macro_state.name, payload.name, sizeof(macro_state.name));
    safe_strcpy(macro_state.params, payload.params, sizeof(macro_state.params));
    safe_strcpy(macro_state.body, payload.body, sizeof(macro_state.body));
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
