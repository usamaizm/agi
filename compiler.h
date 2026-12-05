#ifndef COMPILER_H
#define COMPILER_H

#include "module.h"

typedef struct {
    int optimization_level;
    int pass_count;
    int passes_completed;
    int warnings;
    int errors;
    char target_format[32];
    char compiler_version[32];
} CompilerState;

void compiler_init(void* state);
void compiler_run(void* state);
void compiler_cleanup(void* state);

void compiler_set_optimization(CompilerState* cs, int level);
void compiler_run_pass(CompilerState* cs, int pass_id);
int compiler_get_progress(CompilerState* cs);

CompilerState* compiler_module_state(void);
Module* compiler_module(void);

#endif
