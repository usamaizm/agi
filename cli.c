#include "cli.h"
#include "memory_safety.h"

#include <string.h>
#include <time.h>

static CLIState cli_state = {0};

static int cli_field(const char* field, size_t size,
                     int allow_empty) {
    size_t i = 0;
    while (i < size && field[i] != '\0') i++;
    if (i == size || (i == 0 && !allow_empty)) return 0;
    for (i++; i < size; i++) {
        if (field[i] != '\0') return 0;
    }
    return 1;
}

static int cli_counts_valid(const CLIState* c) {
    return c->option_count >= 0 &&
           c->option_count <= MAX_CLI_OPTIONS &&
           (c->verbose_mode == 0 || c->verbose_mode == 1) &&
           c->last_command_time >= 0;
}

void cli_init(void* state) {
    CLIState* c = (CLIState*)state;
    if (!c) return;
    /* No seeded options, context, or command time: the old
     * built-ins read knowledge/ai/cognition state directly
     * and one wrote learned facts past the teach path. */
    memset(c, 0, sizeof(*c));
}

void cli_run(void* state) {
    /* Ticking parses and calls nothing. */
    (void)state;
}

void cli_cleanup(void* state) {
    cli_init(state);
}

int cli_register_option(CLIState* c, const char* option,
                        const char* desc,
                        int (*callback)(const char*)) {
    if (!c || !option || option[0] == '\0' || !desc ||
        !callback || strlen(option) >= sizeof(c->options[0].option) ||
        strlen(desc) >= sizeof(c->options[0].description) ||
        !cli_counts_valid(c)) {
        return -1;
    }
    for (int i = 0; i < c->option_count; i++) {
        if (strcmp(c->options[i].option, option) == 0) {
            if (c->options[i].callback) return -1;
            /* Complete a reported-only option exactly. */
            safe_strcpy(c->options[i].description, desc, sizeof(c->options[i].description));
            c->options[i].callback = callback;
            return 0;
        }
    }
    if (c->option_count >= MAX_CLI_OPTIONS) return -1;
    CLIOption* entry = &c->options[c->option_count];
    memset(entry, 0, sizeof(*entry));
    safe_strcpy(entry->option, option, sizeof(entry->option));
    safe_strcpy(entry->description, desc, sizeof(entry->description));
    entry->callback = callback;
    c->option_count++;
    return 0;
}

int cli_parse(CLIState* c, const char* input) {
    if (!c || !input || !cli_counts_valid(c)) return -1;

    /* Tokenize exactly without truncating the input: the
     * option is the first word, the argument is the second
     * word (empty when absent), further words reject. */
    const char* cmd = input;
    while (*cmd == ' ') cmd++;
    const char* cmd_end = cmd;
    while (*cmd_end && *cmd_end != ' ') cmd_end++;
    size_t cmd_len = (size_t)(cmd_end - cmd);
    if (cmd_len == 0 || cmd_len >= sizeof(c->options[0].option)) {
        return -1;
    }
    const char* arg = cmd_end;
    while (*arg == ' ') arg++;
    const char* arg_end = arg;
    while (*arg_end && *arg_end != ' ') arg_end++;
    size_t arg_len = (size_t)(arg_end - arg);
    const char* rest = arg_end;
    while (*rest == ' ') rest++;
    if (*rest != '\0' || arg_len >= 128) return -1;

    for (int i = 0; i < c->option_count; i++) {
        if (strlen(c->options[i].option) == cmd_len &&
            strncmp(c->options[i].option, cmd, cmd_len) == 0) {
            if (!c->options[i].callback) return -1;
            char arg_copy[128];
            memcpy(arg_copy, arg, arg_len);
            arg_copy[arg_len] = '\0';
            c->last_command_time = time(NULL);
            return c->options[i].callback(arg_copy);
        }
    }
    return -1;
}

void cli_set_context(CLIState* c, const char* context) {
    if (!c || !context ||
        strlen(context) >= sizeof(c->current_context)) {
        return;
    }
    safe_strcpy(c->current_context, context, sizeof(c->current_context));
}

int cli_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(CLIReportMsg)) {
        return -1;
    }
    CLIReportMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    int totals_only = payload.option[0] == '\0';
    if (!cli_field(payload.option, sizeof(payload.option), 1) ||
        !cli_field(payload.description,
                   sizeof(payload.description), 1) ||
        !cli_field(payload.current_context,
                   sizeof(payload.current_context), 1) ||
        (totals_only && payload.description[0] != '\0') ||
        (payload.verbose_mode != 0 && payload.verbose_mode != 1) ||
        payload.last_command_time < 0 ||
        !cli_counts_valid(&cli_state)) {
        return -1;
    }
    if (!totals_only) {
        if (cli_state.option_count >= MAX_CLI_OPTIONS) return -1;
        for (int i = 0; i < cli_state.option_count; i++) {
            if (strcmp(cli_state.options[i].option,
                       payload.option) == 0) {
                return -1;
            }
        }
        CLIOption* entry =
            &cli_state.options[cli_state.option_count];
        memset(entry, 0, sizeof(*entry));
        memcpy(entry->option, payload.option,
               sizeof(entry->option));
        memcpy(entry->description, payload.description,
               sizeof(entry->description));
        entry->callback = NULL;
        cli_state.option_count++;
    }
    memcpy(cli_state.current_context, payload.current_context,
           sizeof(cli_state.current_context));
    cli_state.verbose_mode = payload.verbose_mode;
    cli_state.last_command_time =
        (time_t)payload.last_command_time;
    return 0;
}

CLIState* cli_module_state(void) {
    return &cli_state;
}

Module* cli_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "cli", &cli_state, cli_init, cli_run,
                      cli_cleanup);
    }
    return &m;
}
