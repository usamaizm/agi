#include "terminal.h"
#include "knowledge.h"
#include "ai.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

static TerminalState terminal_state = {0};

void terminal_init(void* state) {
    TerminalState* t = (TerminalState*)state;
    t->line_count = 0;
    t->cursor_row = 0;
    t->cursor_col = 0;
    strcpy(t->prompt, "agi> ");
    t->echo_enabled = 1;
    t->last_input_time = time(NULL);

    terminal_write(t, "AGI Terminal v0.1.0 initialized");
    terminal_write(t, "Type 'help' for commands");
}

int terminal_write(TerminalState* t, const char* text) {
    if (!t || !text) return -1;
    if (t->line_count >= MAX_TERMINAL_LINES) {
        for (int i = 0; i < MAX_TERMINAL_LINES - 1; i++) {
            strncpy(t->lines[i], t->lines[i + 1], MAX_LINE_LENGTH - 1);
        }
        t->line_count = MAX_TERMINAL_LINES - 1;
    }
    strncpy(t->lines[t->line_count], text, MAX_LINE_LENGTH - 1);
    t->lines[t->line_count][MAX_LINE_LENGTH - 1] = '\0';
    t->line_count++;
    return 0;
}

int terminal_read_line(TerminalState* t, char* buffer, int max_len) {
    (void)t;
    if (!buffer || max_len <= 0) return -1;
    buffer[0] = '\0';
    return 0;
}

void terminal_clear(TerminalState* t) {
    if (!t) return;
    t->line_count = 0;
    t->cursor_row = 0;
    t->cursor_col = 0;
}

void terminal_set_prompt(TerminalState* t, const char* prompt) {
    if (!t || !prompt) return;
    strncpy(t->prompt, prompt, 15);
    t->prompt[15] = '\0';
}

void terminal_run(void* state) {
    TerminalState* t = (TerminalState*)state;
    SystemContext* ctx = agi_context();
    if (!t || !ctx) return;

    KnowledgeState* k = knowledge_module_state();

    
    if (rand() % 100 < 2) {
        char line[MAX_LINE_LENGTH];
        if (k) {
            snprintf(line, MAX_LINE_LENGTH, "Knowledge: %d facts", k->fact_count);
            terminal_write(t, line);
        }
    }

    
    emit_action(ctx, 1, 0.1f, 27);
}

void terminal_cleanup(void* state) {
    TerminalState* t = (TerminalState*)state;
    if (t) {
        printf("[Terminal] Lines displayed: %d\n", t->line_count);
    }
}

TerminalState* terminal_module_state(void) {
    return &terminal_state;
}

Module* terminal_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "terminal", &terminal_state, terminal_init, terminal_run, terminal_cleanup);
    }
    return &m;
}