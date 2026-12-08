#ifndef CLI_H
#define CLI_H

#include "module.h"
#include <time.h>

#define MAX_CLI_OPTIONS 24

typedef struct {
    char option[32];
    char description[64];
    int (*callback)(const char* arg);
} CLIOption;

typedef struct {
    CLIOption options[MAX_CLI_OPTIONS];
    int option_count;
    char current_context[32];
    int verbose_mode;
    time_t last_command_time;
} CLIState;

void cli_init(void* state);
void cli_run(void* state);
void cli_cleanup(void* state);

int cli_register_option(CLIState* c, const char* option, const char* desc, int (*callback)(const char*));
int cli_parse(CLIState* c, const char* input);
void cli_set_context(CLIState* c, const char* context);

CLIState* cli_module_state(void);
Module* cli_module(void);

#endif