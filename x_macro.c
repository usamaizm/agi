#include "x_macro.h"
#include "memory_safety.h"

#include <limits.h>
#include <stdio.h>
#include <string.h>

static XMacroState state = {0};

void x_macro_init(void* state_) {
    XMacroState* xs = (XMacroState*)state_;
    if (!xs) return;
    memset(xs, 0, sizeof(XMacroState));
}

void x_macro_run(void* state_) {
    /* Ticking defines and expands nothing. */
    (void)state_;
}

void x_macro_cleanup(void* state_) {
    x_macro_init(state_);
}

static int fits_whole(const char* text, size_t size) {
    if (!text || text[0] == '\0') return 0;
    return strlen(text) < size;
}

int x_macro_define(XMacroState* xs, const char* macro_name,
                   const char* entries[], int count) {
    if (!xs || !entries || count <= 0 ||
        count > MAX_GENERATED_ENTRIES ||
        !fits_whole(macro_name, sizeof(xs->current_macro))) {
        return -1;
    }
    for (int i = 0; i < count; i++) {
        if (!fits_whole(entries[i], MAX_ENTRY_TEXT)) return -1;
        for (int j = 0; j < i; j++) {
            if (strcmp(entries[i], entries[j]) == 0) return -1;
        }
    }
    int expansion_count = xs->expansion_count;
    memset(xs, 0, sizeof(XMacroState));
    xs->expansion_count = expansion_count;
    safe_strcpy(xs->current_macro, macro_name, sizeof(xs->current_macro));
    xs->entry_count = count;
    for (int i = 0; i < count; i++) {
        safe_strcpy(xs->entries[i], entries[i], sizeof(xs->entries[i]));
    }
    return 0;
}

int x_macro_expand(XMacroState* xs, const char* args, char* out,
                   int max_out) {
    if (!xs || !out || max_out <= 0 ||
        xs->entry_count <= 0 ||
        xs->entry_count > MAX_GENERATED_ENTRIES ||
        xs->expansion_count < 0 ||
        xs->expansion_count >= INT_MAX) {
        return -1;
    }
    size_t args_len = args ? strlen(args) : 0;
    size_t needed = 1; /* terminating NUL */
    for (int i = 0; i < xs->entry_count; i++) {
        if (!fits_whole(xs->entries[i], MAX_ENTRY_TEXT)) return -1;
        needed += strlen(xs->entries[i]) + args_len + 1;
        if (needed > (size_t)max_out) return -1;
    }
    int pos = 0;
    for (int i = 0; i < xs->entry_count; i++) {
        int n = snprintf(out + pos, (size_t)(max_out - pos),
                         "%s%s\n", xs->entries[i],
                         args ? args : "");
        if (n <= 0) return -1;
        pos += n;
    }
    xs->expansion_count++;
    return pos;
}

int x_macro_count(XMacroState* xs) {
    return xs ? xs->entry_count : -1;
}

static int valid_text(const char* text, size_t size) {
    size_t i = 0;
    if (text[0] == '\0') return 0;
    while (i < size && text[i] != '\0') i++;
    if (i == size) return 0;
    for (i++; i < size; i++) {
        if (text[i] != '\0') return 0;
    }
    return 1;
}

int x_macro_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(XMacroReportMsg)) {
        return -1;
    }
    XMacroReportMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    if (!valid_text(payload.macro_name,
                    sizeof(payload.macro_name)) ||
        !valid_text(payload.entry, sizeof(payload.entry)) ||
        state.entry_count < 0 ||
        state.entry_count >= MAX_GENERATED_ENTRIES ||
        (state.entry_count > 0 &&
         strcmp(state.current_macro, payload.macro_name) != 0)) {
        return -1;
    }
    for (int i = 0; i < state.entry_count; i++) {
        if (strcmp(state.entries[i], payload.entry) == 0) {
            return -1;
        }
    }
    if (state.entry_count == 0) {
        memset(state.entries, 0, sizeof(state.entries));
        memset(state.current_list, 0, sizeof(state.current_list));
        safe_strcpy(state.current_macro, payload.macro_name, sizeof(state.current_macro));
    }
    safe_strcpy(state.entries[state.entry_count], payload.entry,
                sizeof(state.entries[0]));
    state.entry_count++;
    return 0;
}

XMacroState* x_macro_module_state(void) {
    return &state;
}

Module* x_macro_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "x_macro", &state, x_macro_init,
                      x_macro_run, x_macro_cleanup);
    }
    return &m;
}
