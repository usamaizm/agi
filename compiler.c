#include "compiler.h"
#include <string.h>
#include <stdio.h>

void compiler_init(void* state) {
    CompilerState* cs = (CompilerState*)state;
    cs->optimization_level = 1;
    cs->pass_count = 5;
    cs->passes_completed = 0;
    cs->warnings = 0;
    cs->errors = 0;
    strncpy(cs->target_format, "elf64", sizeof(cs->target_format) - 1);
    strncpy(cs->compiler_version, "1.0.0", sizeof(cs->compiler_version) - 1);
}

void compiler_run(void* state) {
    CompilerState* cs = (CompilerState*)state;
    for (int i = cs->passes_completed; i < cs->pass_count; i++) {
        compiler_run_pass(cs, i);
    }
}

void compiler_cleanup(void* state) {
    (void)state;
}

void compiler_set_optimization(CompilerState* cs, int level) {
    if (!cs) return;
    if (level < 0) level = 0;
    if (level > 3) level = 3;
    cs->optimization_level = level;
}

void compiler_run_pass(CompilerState* cs, int pass_id) {
    if (!cs) return;
    if (pass_id < 0 || pass_id >= cs->pass_count) {
        cs->errors++;
        return;
    }
    if (pass_id > cs->passes_completed + 1) return;
    cs->passes_completed++;
    if (pass_id == 1) cs->warnings++;
}

int compiler_get_progress(CompilerState* cs) {
    if (!cs || cs->pass_count == 0) return 0;
    return (cs->passes_completed * 100) / cs->pass_count;
}

static CompilerState state = {0};

CompilerState* compiler_module_state(void) {
    return &state;
}

Module* compiler_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "compiler", &state, compiler_init, compiler_run, compiler_cleanup);
    }
    return &m;
}
