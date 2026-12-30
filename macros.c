#include "macros.h"
#include "memory_safety.h"
#include <limits.h>
#include <string.h>

static MacrosState macros_state = {0};

int macro_report_valid(const MacroReportMsg* payload,
                       int require_defined);

static void macros_reset(MacrosState* ms) {
    memset(ms, 0, sizeof(*ms));
    ms->last_lookup = -1;
}

void macros_init(void* state) {
    if (state) macros_reset((MacrosState*)state);
}

void macros_run(void* state) {
    /* Ticking expands nothing. */
    (void)state;
}

void macros_cleanup(void* state) {
    if (state) macros_reset((MacrosState*)state);
}

int macros_add(MacrosState* ms, const char* name, const char* params, const char* body) {
    if (!ms || !name || name[0] == '\0' ||
        strlen(name) >= sizeof(ms->table[0].name) ||
        (params && strlen(params) >= sizeof(ms->table[0].params)) ||
        !body || strlen(body) >= sizeof(ms->table[0].body) ||
        ms->count < 0 || ms->count >= MACROS_TABLE_MAX) {
        return -1;
    }
    for (int i = 0; i < ms->count; i++) {
        if (ms->table[i].is_defined &&
            strcmp(ms->table[i].name, name) == 0) {
            return -1;
        }
    }
    int idx = ms->count;
    macro_define(&ms->table[idx], name, params, body);
    ms->count++;
    return idx;
}

MacroState* macros_lookup(MacrosState* ms, const char* name) {
    if (!ms || !name) return NULL;
    for (int i = 0; i < ms->count; i++) {
        if (ms->table[i].is_defined &&
            strcmp(ms->table[i].name, name) == 0) {
            ms->last_lookup = i;
            return &ms->table[i];
        }
    }
    ms->last_lookup = -1;
    return NULL;
}

static int macros_ident_char(char c) {
    return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') ||
           (c >= '0' && c <= '9') || c == '_';
}

void macros_expand_all(MacrosState* ms, const char* input, char* out, int max_out) {
    if (!ms || !input || !out || max_out <= 0) return;
    if (strlen(input) >= 4096) return;
    char result[4096];
    size_t used = 0;
    int uses[MACROS_TABLE_MAX] = {0};
    const char* pos = input;
    while (*pos) {
        if (macros_ident_char(*pos)) {
            const char* end = pos;
            while (macros_ident_char(*end)) end++;
            size_t token_len = (size_t)(end - pos);
            int matched = -1;
            for (int i = 0; i < ms->count; i++) {
                if (ms->table[i].is_defined &&
                    strlen(ms->table[i].name) == token_len &&
                    strncmp(pos, ms->table[i].name, token_len) == 0) {
                    matched = i;
                    break;
                }
            }
            const char* piece = matched >= 0 ? ms->table[matched].body : pos;
            size_t piece_len = matched >= 0 ? strlen(piece) : token_len;
            if (used + piece_len >= sizeof(result)) return;
            memcpy(result + used, piece, piece_len);
            used += piece_len;
            if (matched >= 0) uses[matched]++;
            pos = end;
        } else {
            if (used + 1 >= sizeof(result)) return;
            result[used++] = *pos++;
        }
    }
    result[used] = '\0';
    if (used >= (size_t)max_out) return;
    safe_strcpy(out, result, (size_t)max_out);
    for (int i = 0; i < ms->count; i++) {
        int room = INT_MAX - ms->table[i].expansion_count;
        ms->table[i].expansion_count +=
            uses[i] < room ? uses[i] : room;
    }
}

int macros_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(MacroReportMsg)) {
        return -1;
    }
    MacroReportMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    if (!macro_report_valid(&payload, 1) ||
        macros_state.count < 0 ||
        macros_state.count >= MACROS_TABLE_MAX) {
        return -1;
    }
    for (int i = 0; i < macros_state.count; i++) {
        if (macros_state.table[i].is_defined &&
            strcmp(macros_state.table[i].name, payload.name) == 0) {
            return -1;
        }
    }
    MacroState* entry = &macros_state.table[macros_state.count];
    memset(entry, 0, sizeof(*entry));
    safe_strcpy(entry->name, payload.name, sizeof(entry->name));
    safe_strcpy(entry->params, payload.params, sizeof(entry->params));
    safe_strcpy(entry->body, payload.body, sizeof(entry->body));
    entry->expansion_count = payload.expansion_count;
    entry->is_defined = 1;
    macros_state.count++;
    return 0;
}

MacrosState* macros_module_state(void) {
    return &macros_state;
}

Module* macros_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "macros", &macros_state, macros_init, macros_run, macros_cleanup);
    }
    return &m;
}
