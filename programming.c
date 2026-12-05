#include "programming.h"
#include "module.h"
#include <stdio.h>
#include <string.h>
#include <time.h>
#include <stdlib.h>

static ProgrammingState programming_state = {0};
static Module programming_mod;

void programming_init(void* state) {
    ProgrammingState* p = (ProgrammingState*)state;
    p->program_count = 0;
    p->active_program = -1;
    p->variable_count = 0;
    p->function_count = 0;
    p->total_execution_errors = 0;
    p->successful_executions = 0;
    p->last_execution_time = 0;
    printf("[Programming] Module initialized\n");
}

void programming_run(void* state) {
    ProgrammingState* p = (ProgrammingState*)state;
    SystemContext* ctx = agi_context();
    if (!p || !ctx) return;

    for (int i = 0; i < p->program_count; i++) {
        if (p->programs[i].running) {
            p->programs[i].execution_count++;
        }
    }
}

void programming_cleanup(void* state) {
    ProgrammingState* p = (ProgrammingState*)state;
    if (p) {
        printf("[Programming] Programs: %d, Variables: %d, Functions: %d\n",
               p->program_count, p->variable_count, p->function_count);
        printf("[Programming] Executions: %d errors, %d successful\n",
               p->total_execution_errors, p->successful_executions);
    }
}

int programming_create_program(ProgrammingState* p, const char* name, ProgrammingLanguage lang) {
    if (!p || !name || p->program_count >= MAX_PROGRAMS) return -1;

    Program* prog = &p->programs[p->program_count++];
    strncpy(prog->name, name, PROGRAM_NAME_MAX - 1);
    prog->name[PROGRAM_NAME_MAX - 1] = '\0';
    prog->language = lang;
    prog->code_lines = 0;
    prog->compiled = false;
    prog->running = false;
    prog->created_at = time(NULL);
    prog->execution_count = 0;

    printf("[Programming] Created program: %s (lang=%d)\n", name, lang);
    return p->program_count - 1;
}

int programming_add_code_line(ProgrammingState* p, const char* line) {
    if (!p || p->active_program < 0 || !line) return -1;

    Program* prog = &p->programs[p->active_program];
    if (prog->code_lines >= MAX_CODE_LINES) return -1;

    strncpy(prog->code[prog->code_lines++], line, 63);
    prog->code[prog->code_lines - 1][63] = '\0';
    return prog->code_lines - 1;
}

int programming_compile(ProgrammingState* p, int program_index) {
    if (!p || program_index < 0 || program_index >= p->program_count) return -1;

    Program* prog = &p->programs[program_index];

    if (prog->code_lines == 0) {
        printf("[Programming] Error: Empty program\n");
        p->total_execution_errors++;
        return -1;
    }

    for (int i = 0; i < prog->code_lines; i++) {
        if (strncmp(prog->code[i], "ERROR", 5) == 0) {
            printf("[Programming] Compile error at line %d\n", i);
            p->total_execution_errors++;
            return -1;
        }
    }

    prog->compiled = true;
    printf("[Programming] Compiled: %s (%d lines)\n", prog->name, prog->code_lines);
    return 0;
}

int programming_run_program(ProgrammingState* p, int program_index) {
    if (!p || program_index < 0 || program_index >= p->program_count) return -1;

    Program* prog = &p->programs[program_index];

    if (!prog->compiled) {
        if (programming_compile(p, program_index) != 0) {
            return -1;
        }
    }

    prog->running = true;
    prog->execution_count++;
    p->last_execution_time = time(NULL);
    p->successful_executions++;

    printf("[Programming] Running: %s\n", prog->name);

    for (int i = 0; i < prog->code_lines; i++) {
        if (strncmp(prog->code[i], "PRINT", 5) == 0) {
            printf("[Programming] Output: %s\n", prog->code[i] + 6);
        } else if (strncmp(prog->code[i], "SET ", 4) == 0) {
            char var[24], val[16];
            if (sscanf(prog->code[i] + 4, "%s %s", var, val) == 2) {
                programming_set_variable(p, var, "float", (float)atof(val));
            }
        } else if (strncmp(prog->code[i], "CALL ", 5) == 0) {
            for (int j = 0; j < p->function_count; j++) {
                if (strncmp(p->functions[j].name, prog->code[i] + 5, strlen(p->functions[j].name)) == 0) {
                    printf("[Programming] Calling function: %s\n", p->functions[j].name);
                }
            }
        }
    }

    prog->running = false;
    return 0;
}

int programming_stop_program(ProgrammingState* p, int program_index) {
    if (!p || program_index < 0 || program_index >= p->program_count) return -1;
    p->programs[program_index].running = false;
    printf("[Programming] Stopped: %s\n", p->programs[program_index].name);
    return 0;
}

int programming_set_variable(ProgrammingState* p, const char* name, const char* type, float value) {
    if (!p || !name || !type) return -1;

    for (int i = 0; i < p->variable_count; i++) {
        if (strcmp(p->variables[i].name, name) == 0) {
            strncpy(p->variables[i].type, type, 15);
            p->variables[i].type[15] = '\0';
            p->variables[i].value = value;
            p->variables[i].initialized = true;
            return 0;
        }
    }

    if (p->variable_count >= MAX_VARIABLES) return -1;

    Variable* v = &p->variables[p->variable_count++];
    strncpy(v->name, name, 23);
    v->name[23] = '\0';
    strncpy(v->type, type, 15);
    v->type[15] = '\0';
    v->value = value;
    v->initialized = true;

    return 0;
}

float programming_get_variable(ProgrammingState* p, const char* name) {
    if (!p || !name) return 0.0f;

    for (int i = 0; i < p->variable_count; i++) {
        if (strcmp(p->variables[i].name, name) == 0) {
            return p->variables[i].value;
        }
    }
    return 0.0f;
}

int programming_define_function(ProgrammingState* p, const char* name, const char** params, int param_count) {
    if (!p || !name || p->function_count >= MAX_FUNCTIONS) return -1;

    Function* f = &p->functions[p->function_count++];
    strncpy(f->name, name, 23);
    f->name[23] = '\0';
    f->param_count = param_count > 8 ? 8 : param_count;

    for (int i = 0; i < f->param_count; i++) {
        strncpy(f->params[i], params[i], 15);
        f->params[i][15] = '\0';
    }

    f->start_line = 0;
    f->defined = true;

    printf("[Programming] Defined function: %s (%d params)\n", name, f->param_count);
    return p->function_count - 1;
}

ProgrammingState* programming_module_state(void) {
    return &programming_state;
}

Module* programming_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "programming", &programming_state, programming_init, programming_run, programming_cleanup);
    }
    return &m;
}