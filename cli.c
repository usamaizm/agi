#include "cli.h"
#include "knowledge.h"
#include "ai.h"
#include "cognition.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

static CLIState cli_state = {0};

int cli_callback_status(const char* arg) {
    (void)arg;
    KnowledgeState* k = knowledge_module_state();
    AIState* ai = ai_module_state();
    printf("=== Status ===\n");
    if (k) printf("Knowledge: %d facts\n", k->fact_count);
    if (ai) printf("AI: %d iterations, error: %.4f\n", ai->training_iterations, ai->total_error);
    return 0;
}

int cli_callback_facts(const char* arg) {
    (void)arg;
    KnowledgeState* k = knowledge_module_state();
    if (k) {
        printf("Facts (%d):\n", k->fact_count);
        for (int i = 0; i < k->fact_count && i < 5; i++) {
            printf("  %s\n", k->facts[i]);
        }
    }
    return 0;
}

int cli_callback_goals(const char* arg) {
    (void)arg;
    Cognition* cognition = cognition_module_state();
    if (cognition) {
        printf("Goal proposals (%d):\n", cognition->goal_count);
        for (int i = 0; i < cognition->goal_count; i++) {
            printf("  %s (priority %.2f, %s)\n", cognition->goals[i].goal_text,
                   cognition->goals[i].priority,
                   cognition->goals[i].active ? "active" : "proposed");
        }
    }
    return 0;
}

int cli_callback_learn(const char* arg) {
    if (!arg) {
        printf("Usage: learn <fact>\n");
        return -1;
    }
    KnowledgeState* k = knowledge_module_state();
    if (k) {
        knowledge_add(k, arg, 4);
        printf("Learned: %s\n", arg);
    }
    return 0;
}

void cli_init(void* state) {
    CLIState* c = (CLIState*)state;
    c->option_count = 0;
    strcpy(c->current_context, "root");
    c->verbose_mode = 0;
    c->last_command_time = time(NULL);

    cli_register_option(c, "status", "Show system status", cli_callback_status);
    cli_register_option(c, "facts", "Show knowledge facts", cli_callback_facts);
    cli_register_option(c, "goals", "Show current goals", cli_callback_goals);
    cli_register_option(c, "learn", "Learn new fact", cli_callback_learn);
}

int cli_register_option(CLIState* c, const char* option, const char* desc, int (*callback)(const char*)) {
    if (!c || !option || !callback || c->option_count >= MAX_CLI_OPTIONS) return -1;

    strncpy(c->options[c->option_count].option, option, 31);
    c->options[c->option_count].option[31] = '\0';
    strncpy(c->options[c->option_count].description, desc, 63);
    c->options[c->option_count].description[63] = '\0';
    c->options[c->option_count].callback = callback;
    c->option_count++;
    return 0;
}

int cli_parse(CLIState* c, const char* input) {
    if (!c || !input) return -1;

    char input_copy[128];
    strncpy(input_copy, input, 127);
    input_copy[127] = '\0';

    char* cmd = strtok(input_copy, " ");
    char* arg = strtok(NULL, " ");

    if (!cmd) return -1;

    for (int i = 0; i < c->option_count; i++) {
        if (strcmp(c->options[i].option, cmd) == 0) {
            c->last_command_time = time(NULL);
            return c->options[i].callback(arg ? arg : "");
        }
    }

    printf("Unknown command: %s\n", cmd);
    return -1;
}

void cli_set_context(CLIState* c, const char* context) {
    if (!c || !context) return;
    strncpy(c->current_context, context, 31);
    c->current_context[31] = '\0';
}

void cli_run(void* state) {
    CLIState* c = (CLIState*)state;
    SystemContext* ctx = agi_context();
    if (!c || !ctx) return;

    if (c->verbose_mode && rand() % 100 < 5) {
        emit_action(ctx, 1, 0.15f, 29);
    }
}

void cli_cleanup(void* state) {
    CLIState* c = (CLIState*)state;
    if (c) {
        printf("[CLI] Options: %d, Context: %s\n", c->option_count, c->current_context);
    }
}

CLIState* cli_module_state(void) {
    return &cli_state;
}

Module* cli_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "cli", &cli_state, cli_init, cli_run, cli_cleanup);
    }
    return &m;
}