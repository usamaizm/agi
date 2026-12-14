#include "shell.h"
#include "knowledge.h"
#include "ai.h"
#include "reasoning.h"
#include "cognition.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

static ShellState shell_state = {0};

int cmd_help(int argc, char** argv) {
    (void)argc; (void)argv;
    printf("Available commands:\n");
    printf("  help     - Show this help\n");
    printf("  status   - Show AGI status\n");
    printf("  facts    - Show knowledge facts\n");
    printf("  goals    - Show current goals\n");
    printf("  think    - Show reasoning thoughts\n");
    printf("  learn    - Add a new fact\n");
    return 0;
}

int cmd_status(int argc, char** argv) {
    (void)argc; (void)argv;
    KnowledgeState* k = knowledge_module_state();
    AIState* ai = ai_module_state();
    Cognition* cognition = cognition_module_state();
    
    printf("=== AGI Status ===\n");
    if (k) printf("Knowledge: %d facts\n", k->fact_count);
    if (ai) printf("AI: %d iterations, error: %.4f\n", ai->training_iterations, ai->total_error);
    if (cognition) {
        int active = 0;
        for (int i = 0; i < cognition->goal_count; i++) if (cognition->goals[i].active) active++;
        printf("Goals: %d proposals, %d active\n", cognition->goal_count, active);
    }
    return 0;
}

int cmd_facts(int argc, char** argv) {
    (void)argc; (void)argv;
    KnowledgeState* k = knowledge_module_state();
    if (!k) return -1;
    
    printf("=== Knowledge Facts (%d) ===\n", k->fact_count);
    for (int i = 0; i < k->fact_count && i < 10; i++) {
        printf("  %d: %s\n", i, k->facts[i]);
    }
    return 0;
}

int cmd_goals(int argc, char** argv) {
    (void)argc; (void)argv;
    Cognition* cognition = cognition_module_state();
    if (!cognition) return -1;
    printf("=== Goal Proposals (%d) ===\n", cognition->goal_count);
    for (int i = 0; i < cognition->goal_count; i++) {
        printf("  %s (priority %.2f, %s)\n", cognition->goals[i].goal_text,
               cognition->goals[i].priority,
               cognition->goals[i].active ? "active" : "proposed");
    }
    return 0;
}

int cmd_think(int argc, char** argv) {
    (void)argc; (void)argv;
    ReasoningState* r = reasoning_module_state();
    if (!r) return -1;
    
    printf("=== Reasoning ===\n");
    printf("Thoughts: %d\n", r->thought_count);
    printf("Inferences: %d\n", r->inference_count);
    printf("Conclusions: %d\n", r->conclusion_count);
    return 0;
}

int cmd_learn(int argc, char** argv) {
    if (argc < 2) {
        printf("Usage: learn <fact>\n");
        return -1;
    }
    KnowledgeState* k = knowledge_module_state();
    if (k) {
        knowledge_add(k, argv[1], 4);
        printf("Learned: %s\n", argv[1]);
    }
    return 0;
}

void shell_init(void* state) {
    ShellState* s = (ShellState*)state;
    s->command_count = 0;
    s->command_history_count = 0;
    s->last_shell_time = time(NULL);
    s->last_command[0] = '\0';

    shell_register_command(s, "help", "Show available commands", cmd_help);
    shell_register_command(s, "status", "Show AGI status", cmd_status);
    shell_register_command(s, "facts", "Show knowledge facts", cmd_facts);
    shell_register_command(s, "goals", "Show current goals", cmd_goals);
    shell_register_command(s, "think", "Show reasoning state", cmd_think);
    shell_register_command(s, "learn", "Learn a new fact", cmd_learn);
}

int shell_register_command(ShellState* s, const char* cmd, const char* help, int (*handler)(int, char**)) {
    if (!s || !cmd || !handler || s->command_count >= MAX_SHELL_COMMANDS) return -1;
    
    strncpy(s->commands[s->command_count].command, cmd, 31);
    s->commands[s->command_count].command[31] = '\0';
    strncpy(s->commands[s->command_count].help, help, 63);
    s->commands[s->command_count].help[63] = '\0';
    s->commands[s->command_count].handler = handler;
    s->command_count++;
    return 0;
}

int shell_execute(ShellState* s, const char* command) {
    if (!s || !command) return -1;

    
    char cmd_copy[128];
    strncpy(cmd_copy, command, 127);
    cmd_copy[127] = '\0';

    char* argv[MAX_COMMAND_ARGS];
    int argc = 0;
    char* token = strtok(cmd_copy, " ");
    while (token && argc < MAX_COMMAND_ARGS) {
        argv[argc++] = token;
        token = strtok(NULL, " ");
    }

    if (argc == 0) return -1;

    
    for (int i = 0; i < s->command_count; i++) {
        if (strcmp(s->commands[i].command, argv[0]) == 0) {
            
            strncpy(s->history[s->command_history_count % 10], command, 127);
            s->history[s->command_history_count % 10][127] = '\0';
            s->command_history_count++;
            strncpy(s->last_command, command, 127);
            s->last_command[127] = '\0';
            s->last_shell_time = time(NULL);
            
            return s->commands[i].handler(argc, argv);
        }
    }

    printf("Unknown command: %s\n", argv[0]);
    return -1;
}

void shell_run(void* state) {
    ShellState* s = (ShellState*)state;
    SystemContext* ctx = agi_context();
    if (!s || !ctx) return;

    
    if (s->command_history_count > 0) {
        emit_action(ctx, 1, 0.2f, 26);
    }
}

void shell_cleanup(void* state) {
    ShellState* s = (ShellState*)state;
    if (s) {
        printf("[Shell] Commands: %d, History: %d\n", s->command_count, s->command_history_count);
    }
}

ShellState* shell_module_state(void) {
    return &shell_state;
}

Module* shell_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "shell", &shell_state, shell_init, shell_run, shell_cleanup);
    }
    return &m;
}