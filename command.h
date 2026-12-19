#ifndef COMMAND_H
#define COMMAND_H

#include "module.h"
#include "port.h"

#define MAX_COMMANDS 48

typedef struct {
    char name[32];
    char syntax[64];
    int module_target; /* -1 = no target */
    /* NULL for a producer-reported command: function pointers
     * never travel by message, so a reported command is not
     * callable until command_register completes it. */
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

/* Register exactly: names/syntax that do not fit whole
 * reject instead of truncating into a collision, and a
 * duplicate rejects unless it completes a reported-only
 * command. Init seeds no commands. */
int command_register(CommandState* c, const char* name, const char* syntax, int module_target, int (*execute)(void*, void*));
/* Execute a registered callable command exactly, passing
 * this state as module_state. Unknown and reported-only
 * commands count one error, record no fabricated result,
 * and reject. */
int command_exec(CommandState* c, const char* cmd, void* args);

/* Binary MSG_NOTIFY payload: appends the producer-reported
 * command exactly (execute NULL) with error/last-result
 * totals. Text fields are zero-padded; an empty name is a
 * totals-only report and then syntax must be empty and
 * module_target -1. Nothing is executed by message. */
typedef struct {
    char name[32];
    char syntax[64];
    int32_t module_target;
    int32_t error_count;
    char last_result[128];
} CommandReportMsg;

/* Real handler (dummy-handler tranche 40): MSG_NOTIFY
 * CommandReportMsg appends the producer-reported command
 * exactly. Unknown types and malformed payloads reject
 * (-1) with state untouched. */
int command_handle_message(const Message* msg);

CommandState* command_module_state(void);
Module* command_module(void);

#endif
