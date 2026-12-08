#ifndef SHELL_H
#define SHELL_H

#include "module.h"
#include <time.h>

#define MAX_SHELL_COMMANDS 32
#define MAX_COMMAND_ARGS 8

typedef struct {
    char command[32];
    char help[64];
    int (*handler)(int argc, char** argv);
} ShellCommand;

typedef struct {
    ShellCommand commands[MAX_SHELL_COMMANDS];
    int command_count;
    char last_command[128];
    int command_history_count;
    char history[10][128];
    time_t last_shell_time;
} ShellState;

void shell_init(void* state);
void shell_run(void* state);
void shell_cleanup(void* state);

int shell_register_command(ShellState* s, const char* cmd, const char* help, int (*handler)(int, char**));
int shell_execute(ShellState* s, const char* command);

ShellState* shell_module_state(void);
Module* shell_module(void);

#endif