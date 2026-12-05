#include "module.h"
#include "context.h"
#include "agi_error.h"
#include <stdio.h>
#include <string.h>

void emit_action(SystemContext* ctx, int type, float value, int module_id) {
    if (!ctx || ctx->action_count >= MAX_ACTIONS) return;
    ctx->actions[ctx->action_count++] = (Action){type, value, module_id};
}

void clear_actions(SystemContext* ctx) {
    if (!ctx) return;
    ctx->action_count = 0;
}

float evaluate_actions(SystemContext* ctx) {
    if (!ctx) return 0.0f;
    float delta = 0.0f;
    for (int i = 0; i < ctx->action_count; i++) {
        Action* a = &ctx->actions[i];
        if (a->type == 1) {
            delta += a->value;
        } else if (a->type == 2) {
            delta -= a->value;
        }
    }
    return delta;
}

void module_create(Module* m, const char* name, void* state, ModuleInit init, ModuleRun run, ModuleCleanup cleanup) {
    if (!m) return;
    strncpy(m->name, name, MODULE_NAME_MAX - 1);
    m->name[MODULE_NAME_MAX - 1] = '\0';
    m->state = state;
    m->init = init;
    m->run = run;
    m->cleanup = cleanup;
    m->weight = 1.0f;
    m->contribution = 0.0f;
    m->active = true;
    m->has_work = NULL;
    m->last_run_us = 0;
    m->skip_count = 0;
}

void module_init(Module* m) {
    if (!m) {
        AGI_REPORT(AGI_ERR_INVALID, "module_init: NULL module");
        return;
    }
    if (m->init && m->state) {
        m->init(m->state);
    }
}

void module_run(Module* m) {
    if (!m || !m->run || !m->active) return;
    m->run(m->state);
}

void module_cleanup(Module* m) {
    if (!m || !m->cleanup) return;
    m->cleanup(m->state);
}

