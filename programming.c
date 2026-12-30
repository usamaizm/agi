#include "programming.h"
#include "memory_safety.h"

#include <math.h>
#include <string.h>
#include <time.h>

static ProgrammingState programming_state = {0};

static int programming_field(const char* field, size_t size,
                             int allow_empty) {
    size_t i = 0;
    while (i < size && field[i] != '\0') i++;
    if (i == size || (i == 0 && !allow_empty)) return 0;
    for (i++; i < size; i++) {
        if (field[i] != '\0') return 0;
    }
    return 1;
}

static int programming_counts_valid(const ProgrammingState* p) {
    return p->program_count >= 0 &&
           p->program_count <= MAX_PROGRAMS &&
           p->variable_count >= 0 &&
           p->variable_count <= MAX_VARIABLES &&
           p->function_count >= 0 &&
           p->function_count <= MAX_FUNCTIONS &&
           p->active_program >= -1 &&
           p->active_program < p->program_count &&
           p->total_execution_errors >= 0 &&
           p->successful_executions >= 0;
}

static int programming_descriptor_valid(int32_t language,
                                        int32_t code_lines,
                                        int32_t compiled,
                                        int32_t running,
                                        int32_t execution_count) {
    return language >= LANG_C && language <= LANG_BASIC &&
           code_lines >= 0 && code_lines <= MAX_CODE_LINES &&
           (compiled == 0 || compiled == 1) &&
           (running == 0 || running == 1) &&
           (!running || compiled) && execution_count >= 0;
}

void programming_init(void* state_) {
    ProgrammingState* p = (ProgrammingState*)state_;
    if (!p) return;
    memset(p, 0, sizeof(*p));
    p->active_program = -1;
}

void programming_run(void* state_) {
    /* Ticking executes nothing and counts no execution. */
    (void)state_;
}

void programming_cleanup(void* state_) {
    programming_init(state_);
}

int programming_create_program(ProgrammingState* p, const char* name,
                               ProgrammingLanguage lang) {
    if (!p || !name || name[0] == '\0' ||
        strlen(name) >= PROGRAM_NAME_MAX ||
        !programming_counts_valid(p) ||
        p->program_count >= MAX_PROGRAMS ||
        !programming_descriptor_valid((int32_t)lang, 0, 0, 0, 0)) {
        return -1;
    }
    for (int i = 0; i < p->program_count; i++) {
        if (strcmp(p->programs[i].name, name) == 0) return -1;
    }
    Program* prog = &p->programs[p->program_count];
    memset(prog, 0, sizeof(*prog));
    safe_strcpy(prog->name, name, sizeof(prog->name));
    prog->language = lang;
    prog->created_at = time(NULL);
    p->active_program = p->program_count;
    p->program_count++;
    return p->program_count - 1;
}

int programming_add_code_line(ProgrammingState* p, const char* line) {
    if (!p || !line || !programming_counts_valid(p) ||
        p->active_program < 0) {
        return -1;
    }
    Program* prog = &p->programs[p->active_program];
    if (prog->code_lines < 0 ||
        prog->code_lines >= MAX_CODE_LINES ||
        strlen(line) >= sizeof(prog->code[0])) {
        return -1;
    }
    memset(prog->code[prog->code_lines], 0,
           sizeof(prog->code[prog->code_lines]));
    safe_strcpy(prog->code[prog->code_lines], line, sizeof(prog->code[prog->code_lines]));
    prog->code_lines++;
    return prog->code_lines - 1;
}

int programming_compile(ProgrammingState* p, int program_index) {
    /* No compiler exists; refuse instead of claiming a
     * compilation nothing performed. */
    (void)p;
    (void)program_index;
    return -1;
}

int programming_run_program(ProgrammingState* p, int program_index) {
    /* No interpreter exists; refuse instead of counting a
     * successful execution nothing performed. */
    (void)p;
    (void)program_index;
    return -1;
}

int programming_stop_program(ProgrammingState* p, int program_index) {
    if (!p || !programming_counts_valid(p) ||
        program_index < 0 || program_index >= p->program_count) {
        return -1;
    }
    p->programs[program_index].running = false;
    return 0;
}

int programming_set_variable(ProgrammingState* p, const char* name,
                             const char* type, float value) {
    if (!p || !name || name[0] == '\0' || !type ||
        type[0] == '\0' || !isfinite(value) ||
        strlen(name) >= sizeof(p->variables[0].name) ||
        strlen(type) >= sizeof(p->variables[0].type) ||
        !programming_counts_valid(p)) {
        return -1;
    }
    for (int i = 0; i < p->variable_count; i++) {
        if (strcmp(p->variables[i].name, name) == 0) {
            memset(p->variables[i].type, 0,
                   sizeof(p->variables[i].type));
            safe_strcpy(p->variables[i].type, type, sizeof(p->variables[i].type));
            p->variables[i].value = value;
            p->variables[i].initialized = true;
            return 0;
        }
    }
    if (p->variable_count >= MAX_VARIABLES) return -1;
    Variable* v = &p->variables[p->variable_count];
    memset(v, 0, sizeof(*v));
    safe_strcpy(v->name, name, sizeof(v->name));
    safe_strcpy(v->type, type, sizeof(v->type));
    v->value = value;
    v->initialized = true;
    p->variable_count++;
    return 0;
}

float programming_get_variable(ProgrammingState* p, const char* name) {
    if (!p || !name || !programming_counts_valid(p)) return NAN;
    for (int i = 0; i < p->variable_count; i++) {
        if (strcmp(p->variables[i].name, name) == 0) {
            return p->variables[i].value;
        }
    }
    return NAN;
}

int programming_define_function(ProgrammingState* p, const char* name,
                                const char** params, int param_count) {
    if (!p || !name || name[0] == '\0' ||
        strlen(name) >= sizeof(p->functions[0].name) ||
        param_count < 0 || param_count > 8 ||
        (param_count > 0 && !params) ||
        !programming_counts_valid(p) ||
        p->function_count >= MAX_FUNCTIONS) {
        return -1;
    }
    for (int i = 0; i < param_count; i++) {
        if (!params[i] || params[i][0] == '\0' ||
            strlen(params[i]) >= sizeof(p->functions[0].params[0])) {
            return -1;
        }
    }
    for (int i = 0; i < p->function_count; i++) {
        if (strcmp(p->functions[i].name, name) == 0) return -1;
    }
    Function* f = &p->functions[p->function_count];
    memset(f, 0, sizeof(*f));
    safe_strcpy(f->name, name, sizeof(f->name));
    for (int i = 0; i < param_count; i++) {
        safe_strcpy(f->params[i], params[i], sizeof(f->params[i]));
    }
    f->param_count = param_count;
    f->defined = true;
    p->function_count++;
    return p->function_count - 1;
}


static int programming_handle_command(const Message* msg) {
    if (!msg || msg->is_remote || msg->size != sizeof(ProgrammingCmdMsg)) return -1;
    ProgrammingCmdMsg p; memcpy(&p, msg->data, sizeof(p));
    ProgrammingState* st = &programming_state;
    if (p.magic != PROGRAMMING_CMD_MAGIC || !programming_counts_valid(st)) return -1;
    if (p.op == PROGRAMMING_CMD_CREATE) {
        if (!programming_field(p.name,sizeof(p.name),0)) return -1;
        return programming_create_program(st,p.name,(ProgrammingLanguage)p.language) >= 0 ? 0 : -1;
    }
    if (p.op == PROGRAMMING_CMD_ADD_LINE) {
        if (!programming_field(p.text,sizeof(p.text),1) || st->active_program < 0) return -1;
        return programming_add_code_line(st,p.text) >= 0 ? 0 : -1;
    }
    if (p.op == PROGRAMMING_CMD_SET_VARIABLE) {
        if (!programming_field(p.name,sizeof(p.name),0) || !programming_field(p.type,sizeof(p.type),0)) return -1;
        return programming_set_variable(st,p.name,p.type,p.value);
    }
    if (p.op == PROGRAMMING_CMD_QUERY_VARIABLE) {
        if (!programming_field(p.name,sizeof(p.name),0)) return -1;
        return isfinite(programming_get_variable(st,p.name)) ? 0 : -1;
    }
    if (p.op == PROGRAMMING_CMD_STOP) return programming_stop_program(st,p.index);
    return -1;
}
int programming_handle_message(const Message* msg) {
    if (msg && msg->type == MSG_REQUEST) return programming_handle_command(msg);
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(ProgrammingReportMsg)) {
        return -1;
    }
    ProgrammingReportMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    ProgrammingState* p = &programming_state;
    if (!programming_field(payload.name, sizeof(payload.name), 1) ||
        payload.total_execution_errors < 0 ||
        payload.successful_executions < 0 ||
        !programming_counts_valid(p)) {
        return -1;
    }
    int append = payload.name[0] != '\0';
    if (append) {
        if (!programming_descriptor_valid(payload.language,
                                          payload.code_lines,
                                          payload.compiled,
                                          payload.running,
                                          payload.execution_count) ||
            p->program_count >= MAX_PROGRAMS) {
            return -1;
        }
        for (int i = 0; i < p->program_count; i++) {
            if (strcmp(p->programs[i].name, payload.name) == 0) {
                return -1;
            }
        }
    } else if (payload.language != 0 || payload.code_lines != 0 ||
               payload.compiled != 0 || payload.running != 0 ||
               payload.execution_count != 0) {
        return -1;
    }
    if (append) {
        Program* prog = &p->programs[p->program_count];
        memset(prog, 0, sizeof(*prog));
        memcpy(prog->name, payload.name, sizeof(prog->name));
        prog->language = (ProgrammingLanguage)payload.language;
        prog->code_lines = payload.code_lines;
        prog->compiled = payload.compiled == 1;
        prog->running = payload.running == 1;
        prog->execution_count = payload.execution_count;
        p->program_count++;
    }
    p->total_execution_errors = payload.total_execution_errors;
    p->successful_executions = payload.successful_executions;
    return 0;
}

ProgrammingState* programming_module_state(void) {
    return &programming_state;
}

Module* programming_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "programming", &programming_state,
                      programming_init, programming_run,
                      programming_cleanup);
    }
    return &m;
}
