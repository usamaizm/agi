#include "compile.h"
#include <string.h>
#include <time.h>

void compile_init(void* state) {
    CompileState* cs = (CompileState*)state;
    cs->source_text[0] = '\0';
    cs->compiled = 0;
    cs->compile_time_ms = 0;
    cs->error_count = 0;
    cs->error_msg[0] = '\0';
    cs->output_size = 0;
}

void compile_run(void* state) {
    CompileState* cs = (CompileState*)state;
    if (cs->source_text[0] == '\0') return;
    compile_execute(cs);
}

void compile_cleanup(void* state) {
    (void)state;
}

void compile_feed(CompileState* cs, const char* source) {
    if (!cs || !source) return;
    strncpy(cs->source_text, source, sizeof(cs->source_text) - 1);
    cs->source_text[sizeof(cs->source_text) - 1] = '\0';
    cs->compiled = 0;
}

void compile_execute(CompileState* cs) {
    if (!cs) return;
    clock_t start = clock();
    int len = (int)strlen(cs->source_text);
    if (len == 0) {
        cs->error_count = 1;
        strncpy(cs->error_msg, "empty source", sizeof(cs->error_msg) - 1);
        cs->compiled = 0;
        return;
    }
    cs->error_count = 0;
    cs->error_msg[0] = '\0';
    cs->output_size = len * 4;
    cs->compiled = 1;
    cs->compile_time_ms = (clock() - start) * 1000 / CLOCKS_PER_SEC;
}

void compile_get_output(CompileState* cs, char* out, int max) {
    if (!cs || !out || max <= 0) return;
    strncpy(out, cs->source_text, max - 1);
    out[max - 1] = '\0';
}

void compile_reset(CompileState* cs) {
    if (!cs) return;
    cs->source_text[0] = '\0';
    cs->compiled = 0;
    cs->compile_time_ms = 0;
    cs->error_count = 0;
    cs->error_msg[0] = '\0';
    cs->output_size = 0;
}

static CompileState state = {0};

CompileState* compile_module_state(void) {
    return &state;
}

Module* compile_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "compile", &state, compile_init, compile_run, compile_cleanup);
    }
    return &m;
}
