#ifndef TERMINAL_H
#define TERMINAL_H

#include "module.h"
#include "port.h"
#include <time.h>

#define MAX_TERMINAL_LINES 32
#define MAX_LINE_LENGTH 128

typedef struct {
    char lines[MAX_TERMINAL_LINES][MAX_LINE_LENGTH];
    int line_count;
    int cursor_row;
    int cursor_col;
    char prompt[16]; /* empty = unreported */
    int echo_enabled;
    time_t last_input_time; /* 0 = unreported */
} TerminalState;

void terminal_init(void* state);
void terminal_run(void* state);
void terminal_cleanup(void* state);

/* Append a line exactly, scrolling when full; a line that
 * does not fit whole rejects instead of truncating. Init
 * writes no banner and invents no prompt or echo mode. */
int terminal_write(TerminalState* t, const char* text);
/* Refused: no input adapter exists, so no line is ever
 * fabricated as read. Buffer and state stay untouched. */
int terminal_read_line(TerminalState* t, char* buffer, int max_len);
void terminal_clear(TerminalState* t);
/* Record the prompt exactly; oversize records nothing. */
void terminal_set_prompt(TerminalState* t, const char* prompt);

/* Binary MSG_NOTIFY payload: appends the producer-reported
 * line exactly (scrolling when full) with cursor/prompt/
 * echo/time totals. Text fields are zero-padded; an empty
 * line is a totals-only report. Cursor row/col stay inside
 * the recorded lines, echo_enabled is exactly 0 or 1, and
 * last_input_time >= 0. Nothing is displayed or read by
 * message. */
typedef struct {
    char line[MAX_LINE_LENGTH];
    char prompt[16];
    int32_t cursor_row;
    int32_t cursor_col;
    int32_t echo_enabled;
    int64_t last_input_time;
} TerminalReportMsg;

/* Real handler (dummy-handler tranche 40): MSG_NOTIFY
 * TerminalReportMsg appends the producer-reported line
 * exactly. Unknown types and malformed payloads reject
 * (-1) with state untouched. */
int terminal_handle_message(const Message* msg);

TerminalState* terminal_module_state(void);
Module* terminal_module(void);

#endif
