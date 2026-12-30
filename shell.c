#include "shell.h"
#include "memory_safety.h"

#include <string.h>
#include <time.h>

static ShellState shell_state = {0};

static int shell_field(const char* field, size_t size,
                       int allow_empty) {
    size_t i = 0;
    while (i < size && field[i] != '\0') i++;
    if (i == size || (i == 0 && !allow_empty)) return 0;
    for (i++; i < size; i++) {
        if (field[i] != '\0') return 0;
    }
    return 1;
}

static int shell_counts_valid(const ShellState* s) {
    return s->command_count >= 0 &&
           s->command_count <= MAX_SHELL_COMMANDS &&
           s->command_history_count >= 0 &&
           s->last_shell_time >= 0;
}

void shell_init(void* state) {
    ShellState* s = (ShellState*)state;
    if (!s) return;
    /* No seeded commands: the old built-ins read knowledge/
     * ai/reasoning/cognition state directly and one wrote
     * learned facts past the teach path. */
    memset(s, 0, sizeof(*s));
}

void shell_run(void* state) {
    /* Ticking executes nothing. */
    (void)state;
}

void shell_cleanup(void* state) {
    shell_init(state);
}

int shell_register_command(ShellState* s, const char* cmd,
                           const char* help,
                           int (*handler)(int, char**)) {
    if (!s || !cmd || cmd[0] == '\0' || !help || !handler ||
        strlen(cmd) >= sizeof(s->commands[0].command) ||
        strlen(help) >= sizeof(s->commands[0].help) ||
        !shell_counts_valid(s)) {
        return -1;
    }
    for (int i = 0; i < s->command_count; i++) {
        if (strcmp(s->commands[i].command, cmd) == 0) {
            if (s->commands[i].handler) return -1;
            /* Complete a reported-only command exactly. */
            safe_strcpy(s->commands[i].help, help, sizeof(s->commands[i].help));
            s->commands[i].handler = handler;
            return 0;
        }
    }
    if (s->command_count >= MAX_SHELL_COMMANDS) return -1;
    ShellCommand* entry = &s->commands[s->command_count];
    memset(entry, 0, sizeof(*entry));
    safe_strcpy(entry->command, cmd, sizeof(entry->command));
    safe_strcpy(entry->help, help, sizeof(entry->help));
    entry->handler = handler;
    s->command_count++;
    return 0;
}

int shell_execute(ShellState* s, const char* command) {
    if (!s || !command || !shell_counts_valid(s) ||
        strlen(command) >= sizeof(s->last_command)) {
        return -1;
    }

    char cmd_copy[128];
    safe_strcpy(cmd_copy, command, sizeof(cmd_copy));

    char* argv[MAX_COMMAND_ARGS];
    int argc = 0;
    char* token = strtok(cmd_copy, " ");
    while (token) {
        if (argc >= MAX_COMMAND_ARGS) return -1;
        argv[argc++] = token;
        token = strtok(NULL, " ");
    }
    if (argc == 0) return -1;

    for (int i = 0; i < s->command_count; i++) {
        if (strcmp(s->commands[i].command, argv[0]) == 0) {
            if (!s->commands[i].handler) return -1;
            safe_strcpy(s->history[s->command_history_count % 10], command,
                        sizeof(s->history[s->command_history_count % 10]));
            s->command_history_count++;
            safe_strcpy(s->last_command, command, sizeof(s->last_command));
            s->last_shell_time = time(NULL);
            return s->commands[i].handler(argc, argv);
        }
    }
    return -1;
}

int shell_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(ShellReportMsg)) {
        return -1;
    }
    ShellReportMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    int totals_only = payload.command[0] == '\0';
    if (!shell_field(payload.command, sizeof(payload.command), 1) ||
        !shell_field(payload.help, sizeof(payload.help), 1) ||
        !shell_field(payload.last_command,
                     sizeof(payload.last_command), 1) ||
        (totals_only && payload.help[0] != '\0') ||
        payload.command_history_count < 0 ||
        (payload.command_history_count == 0) !=
            (payload.last_command[0] == '\0') ||
        payload.last_shell_time < 0 ||
        !shell_counts_valid(&shell_state)) {
        return -1;
    }
    if (!totals_only) {
        if (shell_state.command_count >= MAX_SHELL_COMMANDS) {
            return -1;
        }
        for (int i = 0; i < shell_state.command_count; i++) {
            if (strcmp(shell_state.commands[i].command,
                       payload.command) == 0) {
                return -1;
            }
        }
        ShellCommand* entry =
            &shell_state.commands[shell_state.command_count];
        memset(entry, 0, sizeof(*entry));
        memcpy(entry->command, payload.command,
               sizeof(entry->command));
        memcpy(entry->help, payload.help, sizeof(entry->help));
        entry->handler = NULL;
        shell_state.command_count++;
    }
    memcpy(shell_state.last_command, payload.last_command,
           sizeof(shell_state.last_command));
    shell_state.command_history_count =
        payload.command_history_count;
    /* History contents are unreported, never fabricated. */
    memset(shell_state.history, 0, sizeof(shell_state.history));
    shell_state.last_shell_time =
        (time_t)payload.last_shell_time;
    return 0;
}

ShellState* shell_module_state(void) {
    return &shell_state;
}

Module* shell_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "shell", &shell_state, shell_init,
                      shell_run, shell_cleanup);
    }
    return &m;
}
