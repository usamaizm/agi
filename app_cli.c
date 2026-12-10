#include "app_cli.h"

#include <stdio.h>
#include <string.h>

typedef struct {
    const char *path;
    const char *usage;
    const char *summary;
    AppCliAction action;
} AppCliCommand;

static const AppCliCommand command_registry[] = {
    {"chat", "agi chat", "Start the interactive terminal interface.", APP_CLI_RUN},
    {"run", "agi run --mode <terminal|reactor|autonomous>",
     "Run the canonical runtime in an explicit mode.", APP_CLI_RUN},
    {"status", "agi status", "Show read-only application and runtime capabilities.", APP_CLI_STATUS},
    {"doctor", "agi doctor", "Report supported and unavailable runtime features.", APP_CLI_DOCTOR},
    {"version", "agi version", "Print the application version.", APP_CLI_VERSION},
    {"modules list", "agi modules list", "List modules compiled into this build.", APP_CLI_MODULES_LIST},
    {"models list", "agi models list", "Show the active model provider (if any).", APP_CLI_MODELS_LIST},
    {"config show", "agi config show", "Show supported launch configuration.", APP_CLI_CONFIG_SHOW},
    {"integrations list", "agi integrations list", "Show integration support status.", APP_CLI_INTEGRATIONS_LIST}
};

static const size_t command_count =
    sizeof(command_registry) / sizeof(command_registry[0]);

const char *app_cli_runtime_mode_name(AppRuntimeMode mode) {
    switch (mode) {
        case APP_RUNTIME_TERMINAL: return "terminal";
        case APP_RUNTIME_REACTOR: return "reactor";
        case APP_RUNTIME_AUTONOMOUS: return "autonomous";
        default: return "unknown";
    }
}

static int parse_mode(const char *value, AppRuntimeMode *mode) {
    if (!value || !mode) return -1;
    if (strcmp(value, "terminal") == 0) {
        *mode = APP_RUNTIME_TERMINAL;
    } else if (strcmp(value, "reactor") == 0) {
        *mode = APP_RUNTIME_REACTOR;
    } else if (strcmp(value, "autonomous") == 0) {
        *mode = APP_RUNTIME_AUTONOMOUS;
    } else {
        return -1;
    }
    return 0;
}

static int fail(FILE *stream, const char *message) {
    if (stream) fprintf(stream, "[CLI] %s\n", message);
    return -1;
}

static const AppCliCommand *find_command(const char *path) {
    if (!path) return NULL;
    for (size_t i = 0; i < command_count; ++i) {
        if (strcmp(command_registry[i].path, path) == 0) {
            return &command_registry[i];
        }
    }
    return NULL;
}

static int parse_run_options(int argc, char *argv[], int first,
                             AppCliRequest *request, FILE *error_stream,
                             int require_mode) {
    int selected = 0;
    for (int i = first; i < argc; ++i) {
        const char *value = NULL;
        if (strcmp(argv[i], "--help") == 0 || strcmp(argv[i], "-h") == 0) {
            request->action = APP_CLI_HELP;
            snprintf(request->help_topic, sizeof(request->help_topic), "%s", "run");
            return 0;
        }
        if (strcmp(argv[i], "--mode") == 0) {
            if (i + 1 >= argc) {
                return fail(error_stream, "--mode requires terminal, reactor, or autonomous.");
            }
            value = argv[++i];
        } else if (strncmp(argv[i], "--mode=", 7) == 0) {
            value = argv[i] + 7;
        } else {
            return fail(error_stream, "Unexpected run option. Use 'agi run --help'.");
        }

        if (selected) {
            return fail(error_stream, "Specify --mode only once.");
        }
        if (parse_mode(value, &request->mode) != 0) {
            return fail(error_stream, "Unknown mode. Choose terminal, reactor, or autonomous.");
        }
        selected = 1;
    }

    if (require_mode && !selected) {
        return fail(error_stream, "'agi run' requires an explicit --mode.");
    }
    request->action = APP_CLI_RUN;
    return 0;
}

int app_cli_parse(int argc, char *argv[], AppCliRequest *request,
                  FILE *error_stream) {
    if (!request || argc < 1 || !argv || !argv[0]) {
        return fail(error_stream, "Invalid argument vector.");
    }

    request->action = APP_CLI_RUN;
    request->mode = APP_RUNTIME_TERMINAL;
    request->help_topic[0] = '\0';

    if (argc == 1) return 0;

    if (strcmp(argv[1], "--help") == 0 || strcmp(argv[1], "-h") == 0) {
        if (argc > 4) return fail(error_stream, "Usage: agi help [command [subcommand]].");
        request->action = APP_CLI_HELP;
        if (argc == 4) {
            snprintf(request->help_topic, sizeof(request->help_topic),
                     "%s %s", argv[2], argv[3]);
        } else if (argc == 3) {
            snprintf(request->help_topic, sizeof(request->help_topic), "%s", argv[2]);
        }
        return 0;
    }
    if (strcmp(argv[1], "--version") == 0 || strcmp(argv[1], "-V") == 0 ||
        strcmp(argv[1], "version") == 0) {
        if (argc != 2) return fail(error_stream, "'version' takes no arguments.");
        request->action = APP_CLI_VERSION;
        return 0;
    }
    if (strcmp(argv[1], "help") == 0) {
        if (argc > 4) return fail(error_stream, "Usage: agi help [command [subcommand]].");
        request->action = APP_CLI_HELP;
        if (argc == 4) {
            snprintf(request->help_topic, sizeof(request->help_topic),
                     "%s %s", argv[2], argv[3]);
        } else if (argc == 3) {
            snprintf(request->help_topic, sizeof(request->help_topic), "%s", argv[2]);
        }
        return 0;
    }

    /* Keep the first-generation named-mode syntax working as a compatibility
     * alias while making 'run --mode ...' the canonical form. */
    if (strcmp(argv[1], "--mode") == 0 ||
        strncmp(argv[1], "--mode=", 7) == 0) {
        return parse_run_options(argc, argv, 1, request, error_stream, 1);
    }

    if (strcmp(argv[1], "chat") == 0) {
        if (argc == 2) return 0;
        if (argc == 3 && (strcmp(argv[2], "--help") == 0 ||
                          strcmp(argv[2], "-h") == 0)) {
            request->action = APP_CLI_HELP;
            snprintf(request->help_topic, sizeof(request->help_topic), "%s", "chat");
            return 0;
        }
        return fail(error_stream, "'chat' takes no arguments; use 'agi run --mode ...' for runtime modes.");
    }

    if (strcmp(argv[1], "run") == 0) {
        return parse_run_options(argc, argv, 2, request, error_stream, 1);
    }

    char path[64];
    if (argc >= 3) {
        int written = snprintf(path, sizeof(path), "%s %s", argv[1], argv[2]);
        if (written < 0 || (size_t)written >= sizeof(path)) {
            return fail(error_stream, "Command path is too long.");
        }
    } else {
        snprintf(path, sizeof(path), "%s", argv[1]);
    }

    const AppCliCommand *command = find_command(path);
    if (command) {
        if (argc != (strchr(path, ' ') ? 3 : 2)) {
            return fail(error_stream, "Unexpected arguments for command.");
        }
        request->action = command->action;
        return 0;
    }

    if (strcmp(argv[1], "start") == 0 &&
        (argc == 3 && strcmp(argv[2], "--background") == 0)) {
        return fail(error_stream, "Background service mode is not implemented; use 'agi run --mode reactor' in the foreground.");
    }

    if (argc == 3 && (strcmp(argv[2], "--help") == 0 ||
                      strcmp(argv[2], "-h") == 0)) {
        request->action = APP_CLI_HELP;
        snprintf(request->help_topic, sizeof(request->help_topic), "%s", argv[1]);
        return 0;
    }

    if (strcmp(argv[1], "modules") == 0) {
        return fail(error_stream, "Supported command: 'agi modules list'. Module enable/disable management is not implemented.");
    }
    if (strcmp(argv[1], "models") == 0) {
        return fail(error_stream, "Supported command: 'agi models list'. Model download/catalog management is not implemented.");
    }
    if (strcmp(argv[1], "config") == 0) {
        return fail(error_stream, "Supported command: 'agi config show'. Configuration mutation is not implemented.");
    }
    if (strcmp(argv[1], "integrations") == 0) {
        return fail(error_stream, "Supported command: 'agi integrations list'. Integration lifecycle management is not implemented.");
    }

    return fail(error_stream, "Unknown command. Run 'agi help' to see available commands.");
}

void app_cli_print_help(FILE *stream, const char *executable,
                        const char *topic) {
    if (!stream) return;
    const char *program = executable && executable[0] ? executable : "agi";

    if (topic && topic[0]) {
        const AppCliCommand *command = find_command(topic);
        if (!command && strcmp(topic, "chat") != 0 && strcmp(topic, "run") != 0) {
            char path[64];
            snprintf(path, sizeof(path), "%s list", topic);
            command = find_command(path);
            if (!command && strcmp(topic, "config") == 0) {
                command = find_command("config show");
            } else if (!command && strcmp(topic, "models") == 0) {
                command = find_command("models list");
            } else if (!command && strcmp(topic, "integrations") == 0) {
                command = find_command("integrations list");
            }
        }
        if (!command && strcmp(topic, "chat") != 0 && strcmp(topic, "run") != 0) {
            fprintf(stream, "No help available for '%s'.\n", topic);
            return;
        }
        if (strcmp(topic, "chat") == 0) {
            fprintf(stream, "Usage: %s chat\nStart the interactive terminal interface.\n", program);
        } else if (strcmp(topic, "run") == 0) {
            fprintf(stream, "Usage: %s run --mode <terminal|reactor|autonomous>\nRun the canonical runtime in an explicit mode.\n", program);
        } else {
            fprintf(stream, "Usage: %s %s\n%s\n", program,
                    command->path, command->summary);
        }
        return;
    }

    fprintf(stream,
            "Usage: %s [command]\n"
            "       %s [--mode terminal|reactor|autonomous]\n\n"
            "Commands:\n",
            program, program);
    for (size_t i = 0; i < command_count; ++i) {
        fprintf(stream, "  %-22s %s\n", command_registry[i].usage + 4,
                command_registry[i].summary);
    }
    fprintf(stream,
            "\n"
            "  help [command [subcommand]]  Show command help.\n"
            "  --help, -h            Show this help.\n"
            "  --version, -V         Print the application version.\n\n"
            "Examples:\n"
            "  %s                    Start the interactive terminal.\n"
            "  %s chat               Start the interactive terminal.\n"
            "  %s run --mode reactor Run the event-driven runtime.\n"
            "  %s modules list       List compiled modules.\n\n"
            "The legacy -i and -a switches remain retired and are rejected.\n",
            program, program, program, program);
}
