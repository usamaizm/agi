#include "modules.h"
#include "kernel.h"

#include "server.h"
#include "context.h"

#include "ai.h"
#include "brain.h"
#include "identity.h"
#include "knowledge.h"
#include "knowledge_graph.h"
#include "cognition.h"
#include "vocabulary.h"
#include "reasoning.h"
#include "language.h"
#include "emotion.h"
#include "heart.h"
#include "soul.h"
#include "goal.h"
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
#include "gut.h"

#include "learning.h"
#include "learn.h"
#include "adapt.h"
#include "evolve.h"
#include "metaprogramming.h"
#include "memory.h"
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

#include "error.h"
#include "errors.h"
#include "log.h"
#include "logs.h"

#include <stdio.h>
#include <string.h>
#include <time.h>

static ModulesState modules_state;
static Module modules_mod;

#if defined(__GNUC__) || defined(__clang__)
/* Link fallback for harness/test binaries that link
 * modules.c without the full registry (which pulls every
 * module): registering all is unavailable there and says
 * so. The production binary links module_registry.c,
 * whose strong definition replaces this weak one. */
__attribute__((weak)) int module_registry_register_all(void) {
    return -1;
}
#endif

void modules_init(void* state) {
    ModulesState* m = (ModulesState*)state;
    if (!m) return;
    memset(m, 0, sizeof(*m));
    m->auto_discovery = 1;
    printf("[Modules] Initialized\n");
}

void modules_run(void* state) {
    ModulesState* m = (ModulesState*)state;
    if (!m) return;
    if (m->auto_discovery) {
        printf("[Modules] Auto-discovery: %d modules\n", m->module_count);
        m->auto_discovery = 0;
    }
}

void modules_cleanup(void* state) {
    ModulesState* m = (ModulesState*)state;
    if (!m) m = &modules_state;
    printf("[Modules] Registered: %d\n", m->module_count);
    memset(m, 0, sizeof(*m));
}

int modules_register(ModulesState* m, const char* name, int priority) {
    if (!m || !name || !name[0] ||
        strlen(name) >= sizeof(m->modules[0].name) ||
        m->module_count < 0 || m->module_count >= MAX_MODULES) {
        return -1;
    }
    for (int i = 0; i < m->module_count; i++) {
        if (strcmp(m->modules[i].name, name) == 0) return -1;
    }
    RegisteredModule* mod = &m->modules[m->module_count++];
    memset(mod, 0, sizeof(*mod));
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
    if (!m || !name) return -1;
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
    if (!m || !name) return MOD_STATE_ERROR;
    for (int i = 0; i < m->module_count; i++) {
        if (strcmp(m->modules[i].name, name) == 0) {
            return m->modules[i].state;
        }
    }
    return MOD_STATE_ERROR;
}

void modules_list_all(ModulesState* m) {
    if (!m) return;
    printf("[Modules] List:\n");
    for (int i = 0; i < m->module_count; i++) {
        printf("  - %s (state=%d, runs=%ld)\n", m->modules[i].name, m->modules[i].state, m->modules[i].run_count);
    }
}

void modules_register_all(void) {
    if (module_registry_register_all() != 0) {
        printf("[Modules] Registering all modules failed or "
               "is unavailable in this binary.\n");
        return;
    }
    printf("[Modules] Registered all modules.\n");
}

int modules_handle_message(const Message* msg) {
    if (msg && msg->type == MSG_REQUEST && msg->size == sizeof(ModulesCmdMsg)) {
        ModulesCmdMsg p; memcpy(&p, msg->data, sizeof(p));
        if (p.magic != MODULES_CMD_MAGIC) return -1;
    if (!memchr(p.name,0,sizeof p.name)||!p.name[0]) return -1;
    if (p.op==MODULES_CMD_REGISTER) return modules_register(&modules_state,p.name,p.priority);
    if (p.op==MODULES_CMD_UNREGISTER) return modules_unregister(&modules_state,p.name);
    return -1;
    }
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(ModulesReportMsg)) {
        return -1;
    }
    ModulesReportMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    if (modules_state.module_count < 0 ||
        modules_state.module_count > MAX_MODULES ||
        (payload.auto_discovery != 0 &&
         payload.auto_discovery != 1) ||
        !memchr(modules_state.last_loaded, '\0',
                sizeof(modules_state.last_loaded)) ||
        !memchr(payload.last_loaded, '\0',
                sizeof(payload.last_loaded))) {
        return -1;
    }
    size_t loaded_len = strlen(payload.last_loaded);
    for (size_t i = loaded_len; i < sizeof(payload.last_loaded); i++) {
        if (payload.last_loaded[i] != '\0') return -1;
    }
    if (payload.module_count !=
            (int64_t)modules_state.module_count ||
        payload.auto_discovery !=
            (modules_state.auto_discovery ? 1 : 0) ||
        strcmp(payload.last_loaded,
               modules_state.last_loaded) != 0) {
        return -1;
    }
    return 0;
}

ModulesState* modules_module_state(void) {
    return &modules_state;
}

Module* modules_get_module(void) {
    if (!modules_mod.name[0]) {
        module_create(&modules_mod, "modules", &modules_state,
                      modules_init, modules_run, modules_cleanup);
    }
    return &modules_mod;
}
