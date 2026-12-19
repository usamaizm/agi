#ifndef CLI_H
#define CLI_H

#include "module.h"
#include "port.h"
#include <time.h>

#define MAX_CLI_OPTIONS 24

typedef struct {
    char option[32];
    char description[64];
    /* NULL for a producer-reported option: function pointers
     * never travel by message, so a reported option is not
     * callable until cli_register_option completes it. */
    int (*callback)(const char* arg);
} CLIOption;

typedef struct {
    CLIOption options[MAX_CLI_OPTIONS];
    int option_count;
    char current_context[32]; /* empty = unreported */
    int verbose_mode;
    time_t last_command_time; /* 0 = unreported */
} CLIState;

void cli_init(void* state);
void cli_run(void* state);
void cli_cleanup(void* state);

/* Register exactly: names/descriptions that do not fit whole
 * reject instead of truncating into a collision, and a
 * duplicate rejects unless it completes a reported-only
 * option. Init seeds no options and no context. */
int cli_register_option(CLIState* c, const char* option, const char* desc, int (*callback)(const char*));
/* Parse "<option> [arg]" exactly. Unknown and reported-only
 * options reject with state untouched; a successful call
 * stamps last_command_time. The callback's arg is borrowed
 * for the duration of the call only; copy it to keep it. */
int cli_parse(CLIState* c, const char* input);
/* Record the context exactly; oversize records nothing. */
void cli_set_context(CLIState* c, const char* context);

/* Binary MSG_NOTIFY payload: appends the producer-reported
 * option exactly (callback NULL) with context/verbose/time
 * totals. Text fields are zero-padded; an empty option is a
 * totals-only report and then description must be empty.
 * verbose_mode is exactly 0 or 1, last_command_time >= 0.
 * Nothing is parsed or called by message. */
typedef struct {
    char option[32];
    char description[64];
    char current_context[32];
    int32_t verbose_mode;
    int64_t last_command_time;
} CLIReportMsg;

/* Real handler (dummy-handler tranche 40): MSG_NOTIFY
 * CLIReportMsg appends the producer-reported option
 * exactly. Unknown types and malformed payloads reject
 * (-1) with state untouched. */
int cli_handle_message(const Message* msg);

CLIState* cli_module_state(void);
Module* cli_module(void);

#endif
