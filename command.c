#include "command.h"
#include "knowledge.h"
#include "ai.h"
#include "reasoning.h"
#include "cognition.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

static CommandState command_state = {0};

int cmd_exec_knowledge(void* state, void* args) {
    (void)state; (void)args;
    KnowledgeState* k = knowledge_module_state();
    if (k) {
        snprintf(command_state.last_result, 128, "Knowledge: %d facts", k->fact_count);
        return 0;
    }
    return -1;
}

int cmd_exec_ai(void* state, void* args) {
    (void)state; (void)args;
    AIState* ai = ai_module_state();
    if (ai) {
        snprintf(command_state.last_result, 128, "AI: iter=%d, error=%.4f", ai->training_iterations, ai->total_error);
        return 0;
    }
    return -1;
}

int cmd_exec_reasoning(void* state, void* args) {
    (void)state; (void)args;
    ReasoningState* r = reasoning_module_state();
    if (r) {
        snprintf(command_state.last_result, 128, "Reasoning: %d thoughts, %d conclusions", r->thought_count, r->conclusion_count);
        return 0;
    }
    return -1;
}

int cmd_exec_goals(void* state, void* args) {
    (void)state; (void)args;
    Cognition* cognition = cognition_module_state();
    if (cognition) {
        int active = 0;
        for (int i = 0; i < cognition->goal_count; i++) if (cognition->goals[i].active) active++;
        snprintf(command_state.last_result, 128, "Goals: %d proposals, %d active", cognition->goal_count, active);
        return 0;
    }
    return -1;
}

void command_init(void* state) {
    CommandState* c = (CommandState*)state;
    c->command_count = 0;
    c->error_count = 0;
    c->last_result[0] = '\0';

    command_register(c, "knowledge", "knowledge", 2, cmd_exec_knowledge);
    command_register(c, "ai", "ai", 9, cmd_exec_ai);
    command_register(c, "reasoning", "reasoning", 3, cmd_exec_reasoning);
    command_register(c, "goals", "goals", 1, cmd_exec_goals);
    command_register(c, "status", "status", -1, cmd_exec_knowledge);
    command_register(c, "info", "info", -1, cmd_exec_ai);
}

int command_register(CommandState* c, const char* name, const char* syntax, int module_target, int (*execute)(void*, void*)) {
    if (!c || !name || !execute || c->command_count >= MAX_COMMANDS) return -1;

    strncpy(c->commands[c->command_count].name, name, 31);
    c->commands[c->command_count].name[31] = '\0';
    strncpy(c->commands[c->command_count].syntax, syntax, 63);
    c->commands[c->command_count].syntax[63] = '\0';
    c->commands[c->command_count].module_target = module_target;
    c->commands[c->command_count].execute = execute;
    c->command_count++;
    return 0;
}

int command_exec(CommandState* c, const char* cmd, void* args) {
    if (!c || !cmd) return -1;

    for (int i = 0; i < c->command_count; i++) {
        if (strcmp(c->commands[i].name, cmd) == 0) {
            int result = c->commands[i].execute(NULL, args);
            if (result != 0) {
                c->error_count++;
            }
            return result;
        }
    }

    snprintf(c->last_result, 128, "Unknown command: %s", cmd);
    c->error_count++;
    return -1;
}

void command_run(void* state) {
    CommandState* c = (CommandState*)state;
    SystemContext* ctx = agi_context();
    if (!c || !ctx) return;

    if (c->command_count > 0 && rand() % 100 < 10) {
        emit_action(ctx, 1, 0.15f, 30);
    }
}

void command_cleanup(void* state) {
    CommandState* c = (CommandState*)state;
    if (c) {
        printf("[Command] Registered: %d, Errors: %d\n", c->command_count, c->error_count);
    }
}

CommandState* command_module_state(void) {
    return &command_state;
}

Module* command_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "command", &command_state, command_init, command_run, command_cleanup);
    }
    return &m;
}