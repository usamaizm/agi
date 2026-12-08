#include "macros.h"
#include <string.h>
#include <stdio.h>
#include "context.h"

static MacrosState macros_state = {0};

void macros_init(void* state) {
    (void)state;
}

void macros_run(void* state) {
    MacrosState* ms = (MacrosState*)state;
    if (!ms) return;
    if (ms->count > 0) {
        context_add_reward(0.1f, 0);
    }
}

void macros_cleanup(void* state) {
    (void)state;
}

int macros_add(MacrosState* ms, const char* name, const char* params, const char* body) {
    if (!ms || !name || !body || ms->count >= MACROS_TABLE_MAX) return -1;
    int idx = ms->count;
    macro_define(&ms->table[idx], name, params, body);
    ms->count++;
    return idx;
}

MacroState* macros_lookup(MacrosState* ms, const char* name) {
    if (!ms || !name) return NULL;
    for (int i = 0; i < ms->count; i++) {
        if (strcmp(ms->table[i].name, name) == 0) {
            ms->last_lookup = i;
            return &ms->table[i];
        }
    }
    return NULL;
}

void macros_expand_all(MacrosState* ms, const char* input, char* out, int max_out) {
    if (!ms || !input || !out || max_out <= 0) return;
    char temp[4096];
    snprintf(temp, sizeof(temp), "%s", input);
    char result[4096] = {0};
    char* pos = temp;
    char* write = result;
    int remaining = (int)sizeof(result) - 1;

    while (*pos && remaining > 0) {
        int matched = 0;
        for (int i = 0; i < ms->count; i++) {
            if (!ms->table[i].is_defined) continue;
            size_t nlen = strlen(ms->table[i].name);
            if (strncmp(pos, ms->table[i].name, nlen) == 0) {
                char expanded[512];
                macro_expand(&ms->table[i], "", expanded, sizeof(expanded));
                int written = snprintf(write, remaining, "%s", expanded);
                if (written > 0) {
                    write += written;
                    remaining -= written;
                }
                pos += nlen;
                matched = 1;
                break;
            }
        }
        if (!matched) {
            *write++ = *pos++;
            remaining--;
        }
    }
    *write = '\0';
    snprintf(out, max_out, "%s", result);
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
