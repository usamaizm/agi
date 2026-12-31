#ifndef APP_CLI_H
#define APP_CLI_H

#include <stdio.h>

typedef enum {
    APP_RUNTIME_REACTOR = 0,
    APP_RUNTIME_AUTONOMOUS
} AppRuntimeMode;

typedef enum {
    APP_CLI_RUN = 0,
    APP_CLI_HELP,
    APP_CLI_VERSION,
    APP_CLI_STATUS,
    APP_CLI_DOCTOR,
    APP_CLI_MODULES_LIST,
    APP_CLI_MODELS_LIST,
    APP_CLI_CONFIG_SHOW,
    APP_CLI_INTEGRATIONS_LIST,
    APP_CLI_MODULES_COUNT,
    APP_CLI_MODULES_SHOW,
    APP_CLI_COMPLETION,
    APP_CLI_ONESHOT,
    APP_CLI_MODULES_COMMAND
} AppCliAction;

typedef struct {
    AppCliAction action;
    AppRuntimeMode mode;
    /* --verbose/-v: one-shot commands print init/shutdown logs too.
     * Default one-shot output is the command result only. */
    int verbose;
    char help_topic[64];
    /* Joined one-shot command line for APP_CLI_ONESHOT; the joined
     * payload for APP_CLI_MODULES_COMMAND; module name for
     * APP_CLI_MODULES_SHOW. */
    char command[256];
    /* APP_CLI_MODULES_COMMAND target module and reply timeout. */
    char module_name[32];
    long timeout_ms;
} AppCliRequest;

/* Parse process arguments without starting or mutating the AGI runtime.
 * Returns 0 on success and -1 for invalid command lines. */
int app_cli_parse(int argc, char *argv[], AppCliRequest *request,
                  FILE *error_stream);

/* Print root help or help for a registered command path. */
void app_cli_print_help(FILE *stream, const char *executable,
                        const char *topic);

const char *app_cli_runtime_mode_name(AppRuntimeMode mode);
int app_cli_print_completion(FILE *stream, const char *shell);

#endif
