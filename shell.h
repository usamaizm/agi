#ifndef SHELL_H
#define SHELL_H

#include "module.h"
#include "port.h"
#include <time.h>

#define MAX_SHELL_COMMANDS 32
#define MAX_COMMAND_ARGS 8

typedef struct {
    char command[32];
    char help[64];
    /* NULL for a producer-reported command: function pointers
     * never travel by message, so a reported command is not
     * callable until shell_register_command completes it. */
    int (*handler)(int argc, char** argv);
} ShellCommand;

typedef struct {
    ShellCommand commands[MAX_SHELL_COMMANDS];
    int command_count;
    char last_command[128];
    int command_history_count;
    char history[10][128];
    time_t last_shell_time; /* 0 = unreported */
} ShellState;

void shell_init(void* state);
void shell_run(void* state);
void shell_cleanup(void* state);

/* Register exactly: names/help that do not fit whole reject
 * instead of truncating into a collision, and a duplicate
 * rejects unless it completes a reported-only command.
 * Init seeds no commands. */
int shell_register_command(ShellState* s, const char* cmd, const char* help, int (*handler)(int, char**));
/* Execute exactly: oversize commands and more than
 * MAX_COMMAND_ARGS tokens reject with state untouched
 * instead of truncating or dropping arguments; unknown and
 * reported-only commands reject unrecorded. A callable
 * command is recorded in history exactly before it runs. */
int shell_execute(ShellState* s, const char* command);

/* Binary MSG_NOTIFY payload: appends the producer-reported
 * command exactly (handler NULL) with last-command/history
 * totals. Text fields are zero-padded; an empty command is
 * a totals-only report and then help must be empty.
 * last_command is non-empty exactly while the history count
 * is positive; history contents are unreported and zeroed.
 * Nothing is executed by message. */
typedef struct {
    char command[32];
    char help[64];
    char last_command[128];
    int32_t command_history_count;
    int64_t last_shell_time;
} ShellReportMsg;

/* Real handler (dummy-handler tranche 40): MSG_NOTIFY
 * ShellReportMsg appends the producer-reported command
 * exactly. Unknown types and malformed payloads reject
 * (-1) with state untouched. */
int shell_handle_message(const Message* msg);

ShellState* shell_module_state(void);
Module* shell_module(void);

#endif
