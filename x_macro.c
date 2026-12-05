#include "x_macro.h"
#include <string.h>
#include <stdio.h>

void x_macro_init(void* state) {
    XMacroState* xs = (XMacroState*)state;
    xs->entry_count = 0;
    xs->expansion_count = 0;
    xs->current_macro[0] = '\0';
    xs->current_list[0] = '\0';
}

void x_macro_run(void* state) {
    XMacroState* xs = (XMacroState*)state;
    printf("[x_macro] %d entries defined, %d expansions\n", xs->entry_count, xs->expansion_count);
}

void x_macro_cleanup(void* state) {
    (void)state;
}

int x_macro_define(XMacroState* xs, const char* macro_name, const char* entries[], int count) {
    if (!xs || !macro_name || !entries || count <= 0) return -1;
    if (count > MAX_GENERATED_ENTRIES) count = MAX_GENERATED_ENTRIES;

    strncpy(xs->current_macro, macro_name, sizeof(xs->current_macro) - 1);
    xs->current_macro[sizeof(xs->current_macro) - 1] = '\0';

    xs->entry_count = count;
    for (int i = 0; i < count; i++) {
        strncpy(xs->entries[i], entries[i], MAX_ENTRY_TEXT - 1);
        xs->entries[i][MAX_ENTRY_TEXT - 1] = '\0';
    }
    return 0;
}

int x_macro_expand(XMacroState* xs, const char* args, char* out, int max_out) {
    if (!xs || !out || max_out <= 0) return -1;

    xs->expansion_count++;
    int pos = 0;
    for (int i = 0; i < xs->entry_count && pos < max_out - 1; i++) {
        int n = snprintf(out + pos, max_out - pos, "%s%s\n",
                         xs->entries[i], args ? args : "");
        if (n > 0) pos += n;
        if (pos >= max_out - 1) break;
    }
    out[pos] = '\0';
    return pos;
}

int x_macro_count(XMacroState* xs) {
    return xs ? xs->entry_count : 0;
}

static XMacroState state = {0};

XMacroState* x_macro_module_state(void) {
    return &state;
}

Module* x_macro_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "x_macro", &state, x_macro_init, x_macro_run, x_macro_cleanup);
    }
    return &m;
}
