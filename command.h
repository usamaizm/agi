#ifndef COMMAND_H
#define COMMAND_H

#include "module.h"

#define MAX_COMMANDS 48

typedef struct {
    char name[32];
    char syntax[64];
    int module_target;
    int (*execute)(void* module_state, void* args);
} Command;

typedef struct {
    Command commands[MAX_COMMANDS];
    int command_count;
    char last_result[128];
    int error_count;
} CommandState;

void command_init(void* state);
void command_run(void* state);
void command_cleanup(void* state);

int command_register(CommandState* c, const char* name, const char* syntax, int module_target, int (*execute)(void*, void*));
int command_exec(CommandState* c, const char* cmd, void* args);

CommandState* command_module_state(void);
Module* command_module(void);

#endif