#include "command.h"
#include "memory_safety.h"

#include <string.h>

static CommandState command_state = {0};

static int command_field(const char* field, size_t size,
                         int allow_empty) {
    size_t i = 0;
    while (i < size && field[i] != '\0') i++;
    if (i == size || (i == 0 && !allow_empty)) return 0;
    for (i++; i < size; i++) {
        if (field[i] != '\0') return 0;
    }
    return 1;
}

static int command_counts_valid(const CommandState* c) {
    return c->command_count >= 0 &&
           c->command_count <= MAX_COMMANDS &&
           c->error_count >= 0;
}

void command_init(void* state) {
    CommandState* c = (CommandState*)state;
    if (!c) return;
    /* No seeded commands: the old built-ins read knowledge/
     * ai/reasoning/cognition state directly. */
    memset(c, 0, sizeof(*c));
}

void command_run(void* state) {
    /* Ticking executes nothing. */
    (void)state;
}

void command_cleanup(void* state) {
    command_init(state);
}

int command_register(CommandState* c, const char* name,
                     const char* syntax, int module_target,
                     int (*execute)(void*, void*)) {
    if (!c || !name || name[0] == '\0' || !syntax ||
        module_target < -1 || !execute ||
        strlen(name) >= sizeof(c->commands[0].name) ||
        strlen(syntax) >= sizeof(c->commands[0].syntax) ||
        !command_counts_valid(c)) {
        return -1;
    }
    for (int i = 0; i < c->command_count; i++) {
        if (strcmp(c->commands[i].name, name) == 0) {
            if (c->commands[i].execute) return -1;
            /* Complete a reported-only command exactly. */
            safe_strcpy(c->commands[i].syntax, syntax,
                        sizeof(c->commands[i].syntax));
            c->commands[i].module_target = module_target;
            c->commands[i].execute = execute;
            return 0;
        }
    }
    if (c->command_count >= MAX_COMMANDS) return -1;
    Command* entry = &c->commands[c->command_count];
    memset(entry, 0, sizeof(*entry));
    safe_strcpy(entry->name, name, sizeof(entry->name));
    safe_strcpy(entry->syntax, syntax, sizeof(entry->syntax));
    entry->module_target = module_target;
    entry->execute = execute;
    c->command_count++;
    return 0;
}

int command_exec(CommandState* c, const char* cmd, void* args) {
    if (!c || !cmd || cmd[0] == '\0' ||
        !command_counts_valid(c)) {
        return -1;
    }
    for (int i = 0; i < c->command_count; i++) {
        if (strcmp(c->commands[i].name, cmd) == 0) {
            if (!c->commands[i].execute) {
                c->error_count++;
                return -1;
            }
            int result = c->commands[i].execute(c, args);
            if (result != 0) c->error_count++;
            return result;
        }
    }
    c->error_count++;
    return -1;
}

int command_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(CommandReportMsg)) {
        return -1;
    }
    CommandReportMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    int totals_only = payload.name[0] == '\0';
    if (!command_field(payload.name, sizeof(payload.name), 1) ||
        !command_field(payload.syntax, sizeof(payload.syntax), 1) ||
        !command_field(payload.last_result,
                       sizeof(payload.last_result), 1) ||
        (totals_only &&
         (payload.syntax[0] != '\0' ||
          payload.module_target != -1)) ||
        payload.module_target < -1 ||
        payload.error_count < 0 ||
        !command_counts_valid(&command_state)) {
        return -1;
    }
    if (!totals_only) {
        if (command_state.command_count >= MAX_COMMANDS) {
            return -1;
        }
        for (int i = 0; i < command_state.command_count; i++) {
            if (strcmp(command_state.commands[i].name,
                       payload.name) == 0) {
                return -1;
            }
        }
        Command* entry =
            &command_state.commands[command_state.command_count];
        memset(entry, 0, sizeof(*entry));
        memcpy(entry->name, payload.name, sizeof(entry->name));
        memcpy(entry->syntax, payload.syntax,
               sizeof(entry->syntax));
        entry->module_target = payload.module_target;
        entry->execute = NULL;
        command_state.command_count++;
    }
    memcpy(command_state.last_result, payload.last_result,
           sizeof(command_state.last_result));
    command_state.error_count = payload.error_count;
    return 0;
}

CommandState* command_module_state(void) {
    return &command_state;
}

Module* command_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "command", &command_state,
                      command_init, command_run,
                      command_cleanup);
    }
    return &m;
}
