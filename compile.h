#ifndef COMPILE_H
#define COMPILE_H

#include "module.h"

typedef struct {
    char source_text[512];
    int compiled;
    long compile_time_ms;
    int error_count;
    char error_msg[128];
    int output_size;
} CompileState;

void compile_init(void* state);
void compile_run(void* state);
void compile_cleanup(void* state);

void compile_feed(CompileState* cs, const char* source);
void compile_execute(CompileState* cs);
void compile_get_output(CompileState* cs, char* out, int max);
void compile_reset(CompileState* cs);

CompileState* compile_module_state(void);
Module* compile_module(void);

#endif
