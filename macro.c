#include "macro.h"
#include <string.h>
#include <stdio.h>
#include "context.h"

static MacroState macro_state = {0};

void macro_init(void* state) {
    (void)state;
}

void macro_run(void* state) {
    MacroState* ms = (MacroState*)state;
    if (!ms) return;
    if (ms->is_defined && ms->expansion_count > 0) {
        context_add_reward(0.1f, 0);
    }
}

void macro_cleanup(void* state) {
    (void)state;
}

void macro_define(MacroState* ms, const char* name, const char* params, const char* body) {
    if (!ms || !name || !body) return;
    snprintf(ms->name, sizeof(ms->name), "%s", name);
    if (params)
        snprintf(ms->params, sizeof(ms->params), "%s", params);
    else
        ms->params[0] = '\0';
    snprintf(ms->body, sizeof(ms->body), "%s", body);
    ms->expansion_count = 0;
    ms->is_defined = 1;
}

void macro_expand(MacroState* ms, const char* args, char* out, int max_out) {
    (void)args;
    if (!ms || !ms->is_defined || !out || max_out <= 0) return;
    snprintf(out, max_out, "%s", ms->body);
    ms->expansion_count++;
}

void macro_undef(MacroState* ms) {
    if (!ms) return;
    ms->name[0] = '\0';
    ms->params[0] = '\0';
    ms->body[0] = '\0';
    ms->expansion_count = 0;
    ms->is_defined = 0;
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
