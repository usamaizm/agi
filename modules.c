#include "modules.h"
#include "microkernel.h"

#include "kernel.h"
#include "server.h"
#include "context.h"

#include "ai.h"
#include "brain.h"
#include "identity.h"
#include "knowledge.h"
#include "knowledge_graph_module.h"
#include "cognition.h"
#include "vocabulary.h"
#include "reasoning.h"
#include "language.h"
#include "emotion.h"
#include "heart.h"
#include "soul.h"
#include "goal.h"
#include "goals.h"

#include "io.h"
#include "vision.h"
#include "hearing.h"
#include "speech.h"
#include "network.h"
#include "motor.h"

#include "vitals.h"
#include "spawn.h"
#include "reproduction.h"

#include "creativity.h"
#include "intuition.h"
#include "confusion.h"
#include "consolidation.h"
#include "meta_reasoning.h"
#include "thinking.h"
#include "gut.h"

#include "learning.h"
#include "learn.h"
#include "adapt.h"
#include "evolve.h"
#include "metaprogramming.h"
#include "memory.h"
#include "think.h"
#include "attention.h"
#include "void.h"


#include "programming.h"
#include "stream.h"

#include "time_module.h"
#include "history.h"
#include "encrypt.h"
#include "decrypt.h"
#include "translate.h"
#include "localization.h"
#include "read.h"
#include "write.h"
#include "date.h"
#include "notes.h"
#include "backup.h"
#include "organize.h"

#include "cli.h"
#include "command.h"
#include "shell.h"
#include "terminal.h"
#include "run.h"
#include "make.h"
#include "create.h"
#include "cleanup.h"
#include "tui.h"

#include "ipc.h"
#include "ports.h"
#include "pipes.h"
#include "pipe.h"
#include "pipeline.h"
#include "pipelines.h"

#include "internet.h"
#include "agi.h"

#include "error.h"
#include "errors.h"
#include "agent.h"
#include "agents.h"
#include "log.h"
#include "logs.h"

#include <stdio.h>
#include <string.h>
#include <time.h>

static ModulesState modules_state;
static Module modules_mod;

void modules_init(void* state) {
    ModulesState* m = (ModulesState*)state;
    m->module_count = 0;
    m->last_loaded[0] = '\0';
    m->auto_discovery = 1;
    printf("[Modules] Initialized\n");
}

void modules_run(void* state) {
    ModulesState* m = (ModulesState*)state;
    if (m->auto_discovery) {
        printf("[Modules] Auto-discovery: %d modules\n", m->module_count);
        m->auto_discovery = 0;
    }
}

void modules_cleanup(void* state) {
    (void)state;
    printf("[Modules] Registered: %d\n", modules_state.module_count);
}

int modules_register(ModulesState* m, const char* name, int priority) {
    if (m->module_count >= MAX_MODULES) return -1;
    RegisteredModule* mod = &m->modules[m->module_count++];
    strncpy(mod->name, name, 31);
    mod->name[31] = '\0';
    mod->state = MOD_STATE_INIT;
    mod->last_run = 0;
    mod->run_count = 0;
    mod->cpu_time = 0.0f;
    mod->priority = priority;
    strncpy(m->last_loaded, name, 31);
    m->last_loaded[31] = '\0';
    return 0;
}

int modules_unregister(ModulesState* m, const char* name) {
    for (int i = 0; i < m->module_count; i++) {
        if (strcmp(m->modules[i].name, name) == 0) {
            for (int j = i; j < m->module_count - 1; j++) {
                m->modules[j] = m->modules[j + 1];
            }
            m->module_count--;
            return 0;
        }
    }
    return -1;
}

ModuleState modules_get_state(ModulesState* m, const char* name) {
    for (int i = 0; i < m->module_count; i++) {
        if (strcmp(m->modules[i].name, name) == 0) {
            return m->modules[i].state;
        }
    }
    return MOD_STATE_ERROR;
}

void modules_list_all(ModulesState* m) {
    printf("[Modules] List:\n");
    for (int i = 0; i < m->module_count; i++) {
        printf("  - %s (state=%d, runs=%ld)\n", m->modules[i].name, m->modules[i].state, m->modules[i].run_count);
    }
}

void modules_register_all(void) {
    module_registry_register_all();
    printf("[Modules] Registered all modules.\n");
}

ModulesState* modules_module_state(void) {
    return &modules_state;
}

Module* modules_get_module(void) {
    module_create(&modules_mod, "modules", &modules_state, modules_init, modules_run, modules_cleanup);
    return &modules_mod;
}
