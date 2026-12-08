#ifndef TERMINAL_H
#define TERMINAL_H

#include "module.h"
#include <time.h>

#define MAX_TERMINAL_LINES 32
#define MAX_LINE_LENGTH 128

typedef struct {
    char lines[MAX_TERMINAL_LINES][MAX_LINE_LENGTH];
    int line_count;
    int cursor_row;
    int cursor_col;
    char prompt[16];
    int echo_enabled;
    time_t last_input_time;
} TerminalState;

void terminal_init(void* state);
void terminal_run(void* state);
void terminal_cleanup(void* state);

int terminal_write(TerminalState* t, const char* text);
int terminal_read_line(TerminalState* t, char* buffer, int max_len);
void terminal_clear(TerminalState* t);
void terminal_set_prompt(TerminalState* t, const char* prompt);

TerminalState* terminal_module_state(void);
Module* terminal_module(void);

#endif