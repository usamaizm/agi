/* Dummy-handler tranche 40: interface-cluster handler
 * contracts. Accept records exactly; unknown types and
 * malformed payloads reject (-1) with state untouched;
 * nothing fabricates an option, command, line, screen
 * text, or file, and nothing parses, executes, displays,
 * reads, renders, starts, or perceives by message. */
#include "cli.h"
#include "command.h"
#include "shell.h"
#include "terminal.h"
#include "tui.h"
#include "autonomous.h"
#include "cognition.h"
#include "port.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

/* Standalone-link stubs (same pattern as test_migration):
 * autonomous.c's explicit cycle perceives through the real
 * cognition in production; this test never perceives, so
 * cognition_module_state() returning NULL pins the cycle's
 * honest refusal here. Checked against the real header. */
Cognition* cognition_module_state(void) { return NULL; }
void cognition_perceive(Cognition* c, const char* input) {
    (void)c;
    (void)input;
}
void cognition_cycle(Cognition* c) { (void)c; }

static Message notify(const void* payload, size_t size) {
    Message msg;
    memset(&msg, 0, sizeof(msg));
    msg.type = MSG_NOTIFY;
    msg.size = size;
    memcpy(msg.data, payload, size);
    return msg;
}

static void reject_all_types(int (*handler)(const Message*),
                             const void* payload, size_t size) {
    Message msg = notify(payload, size);
    msg.type = MSG_REQUEST;
    assert(handler(&msg) == -1);
    msg = notify(payload, size - 1);
    assert(handler(&msg) == -1);
    msg = notify(payload, size);
    msg.size = size + 1;
    assert(handler(&msg) == -1);
    assert(handler(NULL) == -1);
}

static int cli_calls;
static char cli_last_arg[128];
static int cli_probe(const char* arg) {
    cli_calls++;
    /* arg is borrowed for the callback only; copy it. */
    strcpy(cli_last_arg, arg);
    return 7;
}

static void test_cli(void) {
    assert(sizeof(CLIReportMsg) <= MAX_MESSAGE_SIZE);
    CLIState* c = cli_module_state();
    cli_init(c);
    cli_init(NULL);
    assert(c->option_count == 0);
    assert(c->current_context[0] == '\0');
    assert(c->verbose_mode == 0 && c->last_command_time == 0);

    CLIReportMsg good;
    memset(&good, 0, sizeof(good));
    strcpy(good.option, "status");
    strcpy(good.description, "Show status");
    strcpy(good.current_context, "root");
    good.verbose_mode = 1;
    good.last_command_time = 1234;
    Message msg = notify(&good, sizeof(good));
    assert(cli_handle_message(&msg) == 0);
    assert(c->option_count == 1);
    assert(strcmp(c->options[0].option, "status") == 0);
    assert(c->options[0].callback == NULL);
    assert(strcmp(c->current_context, "root") == 0);
    assert(c->verbose_mode == 1);
    assert(c->last_command_time == 1234);

    /* Duplicate, bad totals, and unpadded text reject. */
    assert(cli_handle_message(&msg) == -1);
    CLIReportMsg bad = good;
    strcpy(bad.option, "other");
    bad.verbose_mode = 2;
    msg = notify(&bad, sizeof(bad));
    assert(cli_handle_message(&msg) == -1);
    bad = good;
    strcpy(bad.option, "other");
    bad.last_command_time = -1;
    msg = notify(&bad, sizeof(bad));
    assert(cli_handle_message(&msg) == -1);
    bad = good;
    strcpy(bad.option, "other");
    bad.description[20] = 'x'; /* garbage after NUL */
    msg = notify(&bad, sizeof(bad));
    assert(cli_handle_message(&msg) == -1);
    assert(c->option_count == 1 && c->verbose_mode == 1);
    reject_all_types(cli_handle_message, &good, sizeof(good));

    /* Reported-only option is not callable; registration
     * completes it exactly, then parse is exact. */
    cli_calls = 0;
    assert(cli_parse(c, "status") == -1);
    assert(cli_calls == 0 && c->last_command_time == 1234);
    assert(cli_register_option(c, "status", "Show status",
                               cli_probe) == 0);
    assert(cli_register_option(c, "status", "Again",
                               cli_probe) == -1);
    assert(cli_parse(c, "status now") == 7);
    assert(cli_calls == 1 && strcmp(cli_last_arg, "now") == 0);
    assert(c->last_command_time > 1234);
    assert(cli_parse(c, "status a b") == -1);
    assert(cli_parse(c, "missing") == -1);
    assert(cli_parse(c, "") == -1);
    assert(cli_calls == 1);
    assert(cli_register_option(
               c, "a-name-that-is-far-too-long-to-fit", "x",
               cli_probe) == -1);
    cli_set_context(c, "a-context-that-is-far-too-long-xx");
    assert(strcmp(c->current_context, "root") == 0);
    cli_set_context(c, "lab");
    assert(strcmp(c->current_context, "lab") == 0);

    /* Totals-only report records totals, appends nothing. */
    CLIReportMsg totals;
    memset(&totals, 0, sizeof(totals));
    strcpy(totals.current_context, "lab");
    totals.verbose_mode = 0;
    totals.last_command_time = 2000;
    msg = notify(&totals, sizeof(totals));
    assert(cli_handle_message(&msg) == 0);
    assert(c->option_count == 1 && c->verbose_mode == 0);
    assert(c->last_command_time == 2000);

    for (int i = 0; i < 200; i++) cli_run(c);
    assert(c->option_count == 1 && cli_calls == 1);
}

static int command_calls;
static int command_probe(void* state, void* args) {
    assert(state == command_module_state());
    assert(args == NULL);
    command_calls++;
    return 3;
}

static void test_command(void) {
    assert(sizeof(CommandReportMsg) <= MAX_MESSAGE_SIZE);
    CommandState* c = command_module_state();
    command_init(c);
    command_init(NULL);
    assert(c->command_count == 0 && c->error_count == 0);
    assert(c->last_result[0] == '\0');

    CommandReportMsg good;
    memset(&good, 0, sizeof(good));
    strcpy(good.name, "knowledge");
    strcpy(good.syntax, "knowledge");
    good.module_target = 2;
    good.error_count = 4;
    strcpy(good.last_result, "Knowledge: 1 facts");
    Message msg = notify(&good, sizeof(good));
    assert(command_handle_message(&msg) == 0);
    assert(c->command_count == 1);
    assert(c->commands[0].execute == NULL);
    assert(c->commands[0].module_target == 2);
    assert(c->error_count == 4);
    assert(strcmp(c->last_result, "Knowledge: 1 facts") == 0);

    assert(command_handle_message(&msg) == -1);
    CommandReportMsg bad = good;
    strcpy(bad.name, "other");
    bad.module_target = -2;
    msg = notify(&bad, sizeof(bad));
    assert(command_handle_message(&msg) == -1);
    bad = good;
    strcpy(bad.name, "other");
    bad.error_count = -1;
    msg = notify(&bad, sizeof(bad));
    assert(command_handle_message(&msg) == -1);
    assert(c->command_count == 1 && c->error_count == 4);
    reject_all_types(command_handle_message, &good,
                     sizeof(good));

    command_calls = 0;
    assert(command_exec(c, "knowledge", NULL) == -1);
    assert(command_calls == 0 && c->error_count == 5);
    assert(command_register(c, "knowledge", "knowledge", 2,
                            command_probe) == 0);
    assert(command_register(c, "knowledge", "again", 2,
                            command_probe) == -1);
    assert(command_exec(c, "knowledge", NULL) == 3);
    assert(command_calls == 1 && c->error_count == 6);
    assert(command_exec(c, "missing", NULL) == -1);
    assert(c->error_count == 7);

    for (int i = 0; i < 200; i++) command_run(c);
    assert(c->command_count == 1 && command_calls == 1);
}

static int shell_calls;
static int shell_probe(int argc, char** argv) {
    assert(argc == 2);
    assert(strcmp(argv[0], "status") == 0);
    assert(strcmp(argv[1], "now") == 0);
    shell_calls++;
    return 5;
}

static void test_shell(void) {
    assert(sizeof(ShellReportMsg) <= MAX_MESSAGE_SIZE);
    ShellState* s = shell_module_state();
    shell_init(s);
    shell_init(NULL);
    assert(s->command_count == 0);
    assert(s->command_history_count == 0);
    assert(s->last_command[0] == '\0');
    assert(s->last_shell_time == 0);

    ShellReportMsg good;
    memset(&good, 0, sizeof(good));
    strcpy(good.command, "status");
    strcpy(good.help, "Show status");
    strcpy(good.last_command, "status now");
    good.command_history_count = 3;
    good.last_shell_time = 99;
    Message msg = notify(&good, sizeof(good));
    assert(shell_handle_message(&msg) == 0);
    assert(s->command_count == 1);
    assert(s->commands[0].handler == NULL);
    assert(s->command_history_count == 3);
    assert(strcmp(s->last_command, "status now") == 0);
    assert(s->history[0][0] == '\0'); /* contents unreported */

    assert(shell_handle_message(&msg) == -1);
    ShellReportMsg bad = good;
    strcpy(bad.command, "other");
    bad.command_history_count = 0; /* last still set */
    msg = notify(&bad, sizeof(bad));
    assert(shell_handle_message(&msg) == -1);
    bad = good;
    strcpy(bad.command, "other");
    bad.last_shell_time = -1;
    msg = notify(&bad, sizeof(bad));
    assert(shell_handle_message(&msg) == -1);
    assert(s->command_count == 1);
    assert(s->command_history_count == 3);
    reject_all_types(shell_handle_message, &good, sizeof(good));

    shell_calls = 0;
    assert(shell_execute(s, "status now") == -1);
    assert(shell_calls == 0 && s->command_history_count == 3);
    assert(shell_register_command(s, "status", "Show status",
                                  shell_probe) == 0);
    assert(shell_register_command(s, "status", "Again",
                                  shell_probe) == -1);
    assert(shell_execute(s, "status now") == 5);
    assert(shell_calls == 1 && s->command_history_count == 4);
    assert(strcmp(s->history[3], "status now") == 0);
    assert(s->last_shell_time > 99);
    /* Extra arguments reject instead of being dropped. */
    assert(shell_execute(s, "a b c d e f g h i") == -1);
    assert(shell_execute(s, "missing") == -1);
    assert(shell_calls == 1 && s->command_history_count == 4);

    for (int i = 0; i < 200; i++) shell_run(s);
    assert(s->command_count == 1 && shell_calls == 1);
}

static void test_terminal(void) {
    assert(sizeof(TerminalReportMsg) <= MAX_MESSAGE_SIZE);
    TerminalState* t = terminal_module_state();
    terminal_init(t);
    terminal_init(NULL);
    assert(t->line_count == 0 && t->prompt[0] == '\0');
    assert(t->echo_enabled == 0 && t->last_input_time == 0);

    TerminalReportMsg good;
    memset(&good, 0, sizeof(good));
    strcpy(good.line, "hello");
    strcpy(good.prompt, "agi> ");
    good.cursor_row = 1;
    good.cursor_col = 5;
    good.echo_enabled = 1;
    good.last_input_time = 42;
    Message msg = notify(&good, sizeof(good));
    assert(terminal_handle_message(&msg) == 0);
    assert(t->line_count == 1);
    assert(strcmp(t->lines[0], "hello") == 0);
    assert(strcmp(t->prompt, "agi> ") == 0);
    assert(t->cursor_row == 1 && t->cursor_col == 5);
    assert(t->echo_enabled == 1 && t->last_input_time == 42);

    TerminalReportMsg bad = good;
    bad.cursor_row = 3; /* past recorded lines */
    msg = notify(&bad, sizeof(bad));
    assert(terminal_handle_message(&msg) == -1);
    bad = good;
    bad.echo_enabled = 2;
    msg = notify(&bad, sizeof(bad));
    assert(terminal_handle_message(&msg) == -1);
    bad = good;
    bad.cursor_col = MAX_LINE_LENGTH;
    msg = notify(&bad, sizeof(bad));
    assert(terminal_handle_message(&msg) == -1);
    assert(t->line_count == 1);
    reject_all_types(terminal_handle_message, &good,
                     sizeof(good));

    /* Explicit write is exact; oversize rejects; reading is
     * refused, never fabricated. */
    char big[MAX_LINE_LENGTH + 1];
    memset(big, 'x', sizeof(big) - 1);
    big[sizeof(big) - 1] = '\0';
    assert(terminal_write(t, big) == -1);
    assert(t->line_count == 1);
    assert(terminal_write(t, "world") == 0);
    assert(t->line_count == 2);
    char buffer[16] = "untouched";
    assert(terminal_read_line(t, buffer, sizeof(buffer)) == -1);
    assert(strcmp(buffer, "untouched") == 0);
    terminal_set_prompt(t, "a-prompt-that-is-too-long");
    assert(strcmp(t->prompt, "agi> ") == 0);
    terminal_clear(t);
    assert(t->line_count == 0 && t->cursor_row == 0);

    for (int i = 0; i < 200; i++) terminal_run(t);
    assert(t->line_count == 0);
}

static void test_tui(void) {
    assert(sizeof(TUIReportMsg) <= MAX_MESSAGE_SIZE);
    TUIState* t = tui_module_state();
    tui_init(t);
    tui_init(NULL);
    assert(t->screen[0][0] == ' ');
    assert(t->screen[0][TUI_WIDTH - 1] == '\0');
    assert(t->cursor_x == 0 && t->cursor_y == 0);
    assert(t->bold_mode == 0 && t->inverse_mode == 0);
    assert(t->last_render == 0);

    TUIReportMsg good;
    memset(&good, 0, sizeof(good));
    strcpy(good.text, "hello");
    good.x = 2;
    good.y = 3;
    good.cursor_x = 7;
    good.cursor_y = 3;
    good.bold_mode = 1;
    good.last_render = 77;
    Message msg = notify(&good, sizeof(good));
    assert(tui_handle_message(&msg) == 0);
    assert(strncmp(&t->screen[3][2], "hello", 5) == 0);
    assert(t->cursor_x == 7 && t->bold_mode == 1);
    assert(t->last_render == 77);

    TUIReportMsg bad = good;
    bad.x = TUI_WIDTH - 3; /* text would not fit whole */
    msg = notify(&bad, sizeof(bad));
    assert(tui_handle_message(&msg) == -1);
    bad = good;
    bad.cursor_y = TUI_HEIGHT;
    msg = notify(&bad, sizeof(bad));
    assert(tui_handle_message(&msg) == -1);
    bad = good;
    bad.inverse_mode = 2;
    msg = notify(&bad, sizeof(bad));
    assert(tui_handle_message(&msg) == -1);
    reject_all_types(tui_handle_message, &good, sizeof(good));

    /* Explicit writes/boxes are exact and bounded. */
    assert(tui_write_at(t, TUI_WIDTH - 3, 0, "toolong") == -1);
    assert(tui_write_at(t, 0, 0, "hi") == 2);
    assert(tui_draw_box(t, TUI_WIDTH - 4, 0, 8, 4) == -1);
    assert(tui_draw_box(t, 0, TUI_HEIGHT - 2, 4, 4) == -1);
    assert(tui_draw_box(t, 10, 10, 4, 3) == 0);
    assert(t->screen[10][10] == '+');
    assert(t->screen[12][13] == '+');
    tui_refresh(t);
    assert(t->last_render > 77);

    for (int i = 0; i < 200; i++) tui_run(t);
    assert(strncmp(&t->screen[3][2], "hello", 5) == 0);
}

static void test_autonomous(void) {
    assert(sizeof(AutonomousReportMsg) <= MAX_MESSAGE_SIZE);
    AutonomousState* as = autonomous_module_state();
    autonomous_cleanup(as);
    autonomous_cleanup(NULL);
    assert(as->file_count == 0 && as->running == 0);
    assert(as->source_dir[0] == '\0');

    AutonomousReportMsg good;
    memset(&good, 0, sizeof(good));
    strcpy(good.filename, "notes.txt");
    strcpy(good.source_dir, "autonomous_input");
    good.current_file = 0;
    good.total_lines_read = 12;
    good.total_cycles_run = 120;
    Message msg = notify(&good, sizeof(good));
    assert(autonomous_handle_message(&msg) == 0);
    assert(as->file_count == 1);
    assert(strcmp(as->filenames[0], "notes.txt") == 0);
    assert(as->total_lines_read == 12);
    assert(as->total_cycles_run == 120);
    assert(as->running == 0); /* never started by message */

    assert(autonomous_handle_message(&msg) == -1);
    AutonomousReportMsg bad = good;
    strcpy(bad.filename, "other.txt");
    bad.running = 1;
    msg = notify(&bad, sizeof(bad));
    assert(autonomous_handle_message(&msg) == -1);
    bad = good;
    strcpy(bad.filename, "other.txt");
    bad.current_file = 5;
    msg = notify(&bad, sizeof(bad));
    assert(autonomous_handle_message(&msg) == -1);
    bad = good;
    strcpy(bad.filename, "other.txt");
    bad.total_cycles_run = -1;
    msg = notify(&bad, sizeof(bad));
    assert(autonomous_handle_message(&msg) == -1);
    assert(as->file_count == 1 && as->running == 0);
    reject_all_types(autonomous_handle_message, &good,
                     sizeof(good));

    /* Explicit API: exact add, duplicate/oversize reject,
     * cycle refuses without cognition in this link. */
    assert(autonomous_add_file(as, "notes.txt") == -1);
    assert(autonomous_add_file(as, "more.txt") == 1);
    char big[AUTO_MAX_LINE + 1];
    memset(big, 'x', sizeof(big) - 1);
    big[sizeof(big) - 1] = '\0';
    assert(autonomous_add_file(as, big) == -1);
    autonomous_init(as);
    assert(as->running == 1);
    assert(strcmp(as->source_dir, AUTO_SOURCE_DIR) == 0);
    assert(as->file_count == 0);
    assert(autonomous_add_file(as, "notes.txt") == 0);
    assert(autonomous_run_cycle(as) == -1); /* no cognition */
    autonomous_stop(as);
    assert(as->running == 0);

    for (int i = 0; i < 200; i++) autonomous_run(as);
    assert(as->file_count == 1 && as->running == 0);
    assert(as->total_lines_read == 0);
}

int main(void) {
    test_cli();
    test_command();
    test_shell();
    test_terminal();
    test_tui();
    test_autonomous();
    printf("test_interface_handlers: OK\n");
    return 0;
}
