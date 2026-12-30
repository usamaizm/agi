#include "terminal.h"
#include "memory_safety.h"

#include <string.h>

static TerminalState terminal_state = {0};

static int terminal_field(const char* field, size_t size,
                          int allow_empty) {
    size_t i = 0;
    while (i < size && field[i] != '\0') i++;
    if (i == size || (i == 0 && !allow_empty)) return 0;
    for (i++; i < size; i++) {
        if (field[i] != '\0') return 0;
    }
    return 1;
}

static int terminal_counts_valid(const TerminalState* t) {
    return t->line_count >= 0 &&
           t->line_count <= MAX_TERMINAL_LINES &&
           t->cursor_row >= 0 &&
           t->cursor_row <= MAX_TERMINAL_LINES &&
           t->cursor_col >= 0 &&
           t->cursor_col < MAX_LINE_LENGTH &&
           (t->echo_enabled == 0 || t->echo_enabled == 1) &&
           t->last_input_time >= 0;
}

static void terminal_append(TerminalState* t, const char* text) {
    if (t->line_count >= MAX_TERMINAL_LINES) {
        for (int i = 0; i < MAX_TERMINAL_LINES - 1; i++) {
            memcpy(t->lines[i], t->lines[i + 1],
                   MAX_LINE_LENGTH);
        }
        t->line_count = MAX_TERMINAL_LINES - 1;
    }
    memset(t->lines[t->line_count], 0, MAX_LINE_LENGTH);
    safe_strcpy(t->lines[t->line_count], text, sizeof(t->lines[t->line_count]));
    t->line_count++;
}

void terminal_init(void* state) {
    TerminalState* t = (TerminalState*)state;
    if (!t) return;
    /* No banner lines, prompt, echo mode, or input time is
     * invented. */
    memset(t, 0, sizeof(*t));
}

void terminal_run(void* state) {
    /* Ticking displays and reads nothing. */
    (void)state;
}

void terminal_cleanup(void* state) {
    terminal_init(state);
}

int terminal_write(TerminalState* t, const char* text) {
    if (!t || !text || strlen(text) >= MAX_LINE_LENGTH ||
        !terminal_counts_valid(t)) {
        return -1;
    }
    terminal_append(t, text);
    return 0;
}

int terminal_read_line(TerminalState* t, char* buffer,
                       int max_len) {
    /* Refused until a real input adapter exists instead of
     * returning an empty line as if one was read. */
    (void)t;
    (void)buffer;
    (void)max_len;
    return -1;
}

void terminal_clear(TerminalState* t) {
    if (!t) return;
    memset(t->lines, 0, sizeof(t->lines));
    t->line_count = 0;
    t->cursor_row = 0;
    t->cursor_col = 0;
}

void terminal_set_prompt(TerminalState* t, const char* prompt) {
    if (!t || !prompt ||
        strlen(prompt) >= sizeof(t->prompt)) {
        return;
    }
    safe_strcpy(t->prompt, prompt, sizeof(t->prompt));
}

int terminal_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(TerminalReportMsg)) {
        return -1;
    }
    TerminalReportMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    int totals_only = payload.line[0] == '\0';
    int new_line_count = terminal_state.line_count +
        (totals_only ? 0
                     : (terminal_state.line_count <
                                MAX_TERMINAL_LINES
                            ? 1
                            : 0));
    if (!terminal_field(payload.line, sizeof(payload.line), 1) ||
        !terminal_field(payload.prompt, sizeof(payload.prompt), 1) ||
        payload.cursor_row < 0 ||
        payload.cursor_row > new_line_count ||
        payload.cursor_col < 0 ||
        payload.cursor_col >= MAX_LINE_LENGTH ||
        (payload.echo_enabled != 0 &&
         payload.echo_enabled != 1) ||
        payload.last_input_time < 0 ||
        !terminal_counts_valid(&terminal_state)) {
        return -1;
    }
    if (!totals_only) terminal_append(&terminal_state, payload.line);
    memcpy(terminal_state.prompt, payload.prompt,
           sizeof(terminal_state.prompt));
    terminal_state.cursor_row = payload.cursor_row;
    terminal_state.cursor_col = payload.cursor_col;
    terminal_state.echo_enabled = payload.echo_enabled;
    terminal_state.last_input_time =
        (time_t)payload.last_input_time;
    return 0;
}

TerminalState* terminal_module_state(void) {
    return &terminal_state;
}

Module* terminal_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "terminal", &terminal_state,
                      terminal_init, terminal_run,
                      terminal_cleanup);
    }
    return &m;
}
