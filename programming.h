#ifndef PROGRAMMING_H
#define PROGRAMMING_H

#include <stdbool.h>
#include <stddef.h>
#include <time.h>
#include "module.h"

#define MAX_PROGRAMS 16
#define MAX_VARIABLES 32
#define MAX_FUNCTIONS 8
#define MAX_CODE_LINES 128
#define PROGRAM_NAME_MAX 32

typedef enum {
    LANG_C = 1,
    LANG_PYTHON = 2,
    LANG_JAVASCRIPT = 3,
    LANG_BASIC = 4
} ProgrammingLanguage;

typedef struct {
    char name[PROGRAM_NAME_MAX];
    ProgrammingLanguage language;
    char code[MAX_CODE_LINES][64];
    int code_lines;
    bool compiled;
    bool running;
    time_t created_at;
    int execution_count;
} Program;

typedef struct {
    char name[24];
    char type[16];
    float value;
    bool initialized;
} Variable;

typedef struct {
    char name[24];
    char params[8][16];
    int param_count;
    int start_line;
    bool defined;
} Function;

typedef struct {
    Program programs[MAX_PROGRAMS];
    int program_count;
    int active_program;

    Variable variables[MAX_VARIABLES];
    int variable_count;

    Function functions[MAX_FUNCTIONS];
    int function_count;

    int total_execution_errors;
    int successful_executions;
    time_t last_execution_time;
} ProgrammingState;

void programming_init(void* state);
void programming_run(void* state);
void programming_cleanup(void* state);

int programming_create_program(ProgrammingState* p, const char* name, ProgrammingLanguage lang);
int programming_add_code_line(ProgrammingState* p, const char* line);
int programming_compile(ProgrammingState* p, int program_index);
int programming_run_program(ProgrammingState* p, int program_index);
int programming_stop_program(ProgrammingState* p, int program_index);

int programming_set_variable(ProgrammingState* p, const char* name, const char* type, float value);
float programming_get_variable(ProgrammingState* p, const char* name);
int programming_define_function(ProgrammingState* p, const char* name, const char** params, int param_count);

ProgrammingState* programming_module_state(void);
Module* programming_module(void);

#endif