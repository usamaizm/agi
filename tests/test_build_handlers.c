/* Dummy-handler tranche 25: build-cluster handler
 * contracts. Accept records exactly; unknown types and
 * malformed payloads reject (-1) with state untouched;
 * nothing fabricates expansion, compilation, a pass, a
 * stage, dispatch, or a count, and nothing is expanded,
 * compiled, run, advanced, or dispatched by message. */
#include "macro.h"
#include "macros.h"
#include "compile.h"
#include "compiler.h"
#include "compiling.h"
#include "dispatch.h"
#include "port.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

static Message notify(const void* payload, size_t size) {
    Message msg;
    memset(&msg, 0, sizeof(msg));
    msg.type = MSG_NOTIFY;
    msg.size = size;
    memcpy(msg.data, payload, size);
    return msg;
}

static MacroReportMsg good_macro(void) {
    MacroReportMsg m;
    memset(&m, 0, sizeof(m));
    strcpy(m.name, "MAX");
    strcpy(m.params, "a, b");
    strcpy(m.body, "((a) > (b) ? (a) : (b))");
    m.expansion_count = 3;
    m.is_defined = 1;
    return m;
}

static CompileReportMsg good_compile(void) {
    CompileReportMsg m;
    memset(&m, 0, sizeof(m));
    strcpy(m.source_text, "int main(void) { return 0; }");
    m.compiled = 1;
    m.error_count = 0;
    m.output_size = 4096;
    m.compile_time_ms = 12;
    return m;
}

static CompilerReportMsg good_compiler(void) {
    CompilerReportMsg m;
    memset(&m, 0, sizeof(m));
    strcpy(m.target_format, "elf64");
    strcpy(m.compiler_version, "2.1");
    m.optimization_level = 2;
    m.pass_count = 5;
    m.passes_completed = 3;
    m.warnings = 1;
    m.errors = 0;
    return m;
}

static CompilingReportMsg good_compiling(void) {
    CompilingReportMsg m;
    memset(&m, 0, sizeof(m));
    m.current_stage = 2;
    m.stage_progress = 40;
    m.total_stages = 6;
    m.error_halt = 0;
    m.started_at = 1700000000;
    return m;
}

static DispatchReportMsg good_dispatch(void) {
    DispatchReportMsg m;
    memset(&m, 0, sizeof(m));
    m.type = DISPATCH_INT;
    strcpy(m.port, "counter");
    return m;
}

static void test_macro(void) {
    macro_init(macro_module_state());
    MacroState* ms = macro_module_state();
    assert(!ms->is_defined);
    assert(sizeof(MacroReportMsg) <= MAX_MESSAGE_SIZE);

    MacroReportMsg good = good_macro();
    Message msg = notify(&good, sizeof(good));
    assert(macro_handle_message(&msg) == 0);
    assert(ms->is_defined && strcmp(ms->name, "MAX") == 0);
    assert(strcmp(ms->params, "a, b") == 0);
    assert(strcmp(ms->body, "((a) > (b) ? (a) : (b))") == 0);
    assert(ms->expansion_count == 3);

    /* Unknown type and wrong size reject, state untouched. */
    Message bad = msg;
    bad.type = MSG_REQUEST;
    assert(macro_handle_message(&bad) == -1);
    bad = notify(&good, sizeof(good) - 1);
    assert(macro_handle_message(&bad) == -1);
    assert(macro_handle_message(NULL) == -1);
    assert(strcmp(ms->name, "MAX") == 0 && ms->expansion_count == 3);

    /* Malformed payloads reject, state untouched. */
    MacroReportMsg m = good;
    m.is_defined = 2;
    msg = notify(&m, sizeof(m));
    assert(macro_handle_message(&msg) == -1);
    m = good;
    m.expansion_count = -1;
    msg = notify(&m, sizeof(m));
    assert(macro_handle_message(&msg) == -1);
    m = good;
    m.name[0] = '\0';
    msg = notify(&m, sizeof(m));
    assert(macro_handle_message(&msg) == -1);
    m = good;
    memset(m.name, 'x', sizeof(m.name)); /* unterminated */
    msg = notify(&m, sizeof(m));
    assert(macro_handle_message(&msg) == -1);
    m = good;
    m.body[30] = 'x'; /* garbage past the NUL */
    msg = notify(&m, sizeof(m));
    assert(macro_handle_message(&msg) == -1);
    m = good;
    m.is_defined = 0; /* undefined carrying a definition */
    msg = notify(&m, sizeof(m));
    assert(macro_handle_message(&msg) == -1);
    assert(strcmp(ms->name, "MAX") == 0 && ms->expansion_count == 3);

    /* An undefined report records exactly. */
    memset(&m, 0, sizeof(m));
    msg = notify(&m, sizeof(m));
    assert(macro_handle_message(&msg) == 0);
    assert(!ms->is_defined && ms->name[0] == '\0');

    /* Explicit API: exact define, no truncation, verbatim
     * expansion only when it fits. */
    macro_define(ms, "EMPTY", NULL, "");
    assert(ms->is_defined && ms->params[0] == '\0' &&
           ms->body[0] == '\0' && ms->expansion_count == 0);
    char long_name[64];
    memset(long_name, 'n', sizeof(long_name) - 1);
    long_name[sizeof(long_name) - 1] = '\0';
    macro_define(ms, long_name, NULL, "x"); /* 63 chars: fits */
    assert(strcmp(ms->name, long_name) == 0);
    char too_long[65];
    memset(too_long, 'n', sizeof(too_long) - 1);
    too_long[sizeof(too_long) - 1] = '\0';
    macro_define(ms, too_long, NULL, "y"); /* 64: no-op */
    assert(strcmp(ms->name, long_name) == 0);
    macro_define(ms, "", NULL, "y");
    assert(strcmp(ms->name, long_name) == 0);

    macro_define(ms, "BODY", NULL, "0123456789");
    char out[16];
    strcpy(out, "sentinel");
    macro_expand(ms, "ignored", out, 5); /* too small */
    assert(strcmp(out, "sentinel") == 0);
    assert(ms->expansion_count == 0);
    macro_expand(ms, "ignored", out, sizeof(out));
    assert(strcmp(out, "0123456789") == 0);
    assert(ms->expansion_count == 1);
    macro_undef(ms);
    assert(!ms->is_defined && ms->expansion_count == 0);
    strcpy(out, "sentinel");
    macro_expand(ms, NULL, out, sizeof(out));
    assert(strcmp(out, "sentinel") == 0);

    /* Ticking expands and drifts nothing. */
    macro_define(ms, "TICK", NULL, "tock");
    for (int i = 0; i < 200; i++) macro_run(ms);
    assert(ms->expansion_count == 0 && strcmp(ms->body, "tock") == 0);
}

static void test_macros(void) {
    macros_init(macros_module_state());
    MacrosState* ms = macros_module_state();
    assert(ms->count == 0 && ms->last_lookup == -1);

    MacroReportMsg good = good_macro();
    Message msg = notify(&good, sizeof(good));
    assert(macros_handle_message(&msg) == 0);
    assert(ms->count == 1 && strcmp(ms->table[0].name, "MAX") == 0);
    assert(ms->table[0].expansion_count == 3);

    /* Duplicate and undefined entries reject. */
    assert(macros_handle_message(&msg) == -1);
    MacroReportMsg m;
    memset(&m, 0, sizeof(m));
    msg = notify(&m, sizeof(m));
    assert(macros_handle_message(&msg) == -1);
    Message bad = notify(&good, sizeof(good));
    bad.type = MSG_BROADCAST;
    assert(macros_handle_message(&bad) == -1);
    assert(ms->count == 1);

    /* Explicit add/lookup: duplicates reject, miss is -1. */
    assert(macros_add(ms, "MAX", NULL, "other") == -1);
    assert(macros_add(ms, "MIN", "a, b", "((a) < (b) ? (a) : (b))") == 1);
    assert(macros_lookup(ms, "MIN") == &ms->table[1]);
    assert(ms->last_lookup == 1);
    assert(macros_lookup(ms, "NOPE") == NULL);
    assert(ms->last_lookup == -1);

    /* Whole-token expansion only; no prefix matching. */
    char out[256];
    macros_expand_all(ms, "MAXIMUM MAX and MIN!", out, sizeof(out));
    assert(strcmp(out,
                  "MAXIMUM ((a) > (b) ? (a) : (b)) and "
                  "((a) < (b) ? (a) : (b))!") == 0);
    assert(ms->table[0].expansion_count == 4);
    assert(ms->table[1].expansion_count == 1);

    /* Too-small output: untouched and uncounted. */
    strcpy(out, "sentinel");
    macros_expand_all(ms, "MAX", out, 8);
    assert(strcmp(out, "sentinel") == 0);
    assert(ms->table[0].expansion_count == 4);

    /* Full table rejects by message and by API. */
    macros_init(ms);
    char name[16];
    for (int i = 0; i < MACROS_TABLE_MAX; i++) {
        snprintf(name, sizeof(name), "M%d", i);
        assert(macros_add(ms, name, NULL, "x") == i);
    }
    assert(macros_add(ms, "EXTRA", NULL, "x") == -1);
    msg = notify(&good, sizeof(good));
    assert(macros_handle_message(&msg) == -1);
    assert(ms->count == MACROS_TABLE_MAX);

    for (int i = 0; i < 200; i++) macros_run(ms);
    assert(ms->count == MACROS_TABLE_MAX);
    assert(ms->table[0].expansion_count == 0);
}

static void test_compile(void) {
    compile_init(compile_module_state());
    CompileState* cs = compile_module_state();
    assert(!cs->compiled && cs->source_text[0] == '\0');
    assert(sizeof(CompileReportMsg) <= MAX_MESSAGE_SIZE);

    CompileReportMsg good = good_compile();
    Message msg = notify(&good, sizeof(good));
    assert(compile_handle_message(&msg) == 0);
    assert(cs->compiled && cs->output_size == 4096);
    assert(cs->compile_time_ms == 12 && cs->error_count == 0);
    assert(strcmp(cs->source_text, good.source_text) == 0);

    Message bad = msg;
    bad.type = MSG_RESPONSE;
    assert(compile_handle_message(&bad) == -1);
    bad = notify(&good, sizeof(good) - 1);
    assert(compile_handle_message(&bad) == -1);

    CompileReportMsg m = good;
    m.compiled = 2;
    msg = notify(&m, sizeof(m));
    assert(compile_handle_message(&msg) == -1);
    m = good;
    m.error_count = -1;
    msg = notify(&m, sizeof(m));
    assert(compile_handle_message(&msg) == -1);
    m = good;
    m.output_size = -1;
    msg = notify(&m, sizeof(m));
    assert(compile_handle_message(&msg) == -1);
    m = good;
    m.compile_time_ms = -1;
    msg = notify(&m, sizeof(m));
    assert(compile_handle_message(&msg) == -1);
    m = good;
    m.source_text[0] = '\0'; /* compiled with no source */
    msg = notify(&m, sizeof(m));
    assert(compile_handle_message(&msg) == -1);
    m = good;
    m.compiled = 0; /* output without compilation */
    msg = notify(&m, sizeof(m));
    assert(compile_handle_message(&msg) == -1);
    m = good;
    memset(m.error_msg, 'x', sizeof(m.error_msg));
    msg = notify(&m, sizeof(m));
    assert(compile_handle_message(&msg) == -1);
    assert(cs->compiled && cs->output_size == 4096);

    /* Explicit API: feed resets stale results, over-long
     * feed is a no-op, execution is refused, and no output
     * is fabricated from the source. */
    compile_feed(cs, "int x;");
    assert(strcmp(cs->source_text, "int x;") == 0);
    assert(!cs->compiled && cs->output_size == 0 &&
           cs->compile_time_ms == 0 && cs->error_count == 0);
    char big[600];
    memset(big, 'a', sizeof(big) - 1);
    big[sizeof(big) - 1] = '\0';
    compile_feed(cs, big);
    assert(strcmp(cs->source_text, "int x;") == 0);
    compile_execute(cs);
    assert(!cs->compiled && cs->output_size == 0 &&
           cs->error_count == 0 && cs->error_msg[0] == '\0');
    char out[64];
    strcpy(out, "sentinel");
    compile_get_output(cs, out, sizeof(out));
    assert(out[0] == '\0');

    for (int i = 0; i < 200; i++) compile_run(cs);
    assert(!cs->compiled && strcmp(cs->source_text, "int x;") == 0);
    compile_reset(cs);
    assert(cs->source_text[0] == '\0' && !cs->compiled);
    compile_init(NULL);    /* NULL-safe */
    compile_cleanup(NULL);
}

static void test_compiler(void) {
    compiler_init(compiler_module_state());
    CompilerState* cs = compiler_module_state();
    /* Init invents nothing. */
    assert(cs->optimization_level == -1 && cs->pass_count == 0);
    assert(cs->target_format[0] == '\0' &&
           cs->compiler_version[0] == '\0');
    assert(compiler_get_progress(cs) == -1);
    assert(sizeof(CompilerReportMsg) <= MAX_MESSAGE_SIZE);

    CompilerReportMsg good = good_compiler();
    Message msg = notify(&good, sizeof(good));
    assert(compiler_handle_message(&msg) == 0);
    assert(cs->optimization_level == 2 && cs->pass_count == 5);
    assert(cs->passes_completed == 3 && cs->warnings == 1);
    assert(strcmp(cs->target_format, "elf64") == 0);
    assert(compiler_get_progress(cs) == 60);

    Message bad = msg;
    bad.type = MSG_TIMER;
    assert(compiler_handle_message(&bad) == -1);
    bad = notify(&good, sizeof(good) - 1);
    assert(compiler_handle_message(&bad) == -1);

    CompilerReportMsg m = good;
    m.optimization_level = 4;
    msg = notify(&m, sizeof(m));
    assert(compiler_handle_message(&msg) == -1);
    m = good;
    m.optimization_level = -2;
    msg = notify(&m, sizeof(m));
    assert(compiler_handle_message(&msg) == -1);
    m = good;
    m.passes_completed = 6; /* more than pass_count */
    msg = notify(&m, sizeof(m));
    assert(compiler_handle_message(&msg) == -1);
    m = good;
    m.warnings = -1;
    msg = notify(&m, sizeof(m));
    assert(compiler_handle_message(&msg) == -1);
    m = good;
    memset(m.target_format, 'x', sizeof(m.target_format));
    msg = notify(&m, sizeof(m));
    assert(compiler_handle_message(&msg) == -1);
    assert(cs->passes_completed == 3 && cs->warnings == 1);

    /* Explicit API: no clamping, passes refused. */
    compiler_set_optimization(cs, 3);
    assert(cs->optimization_level == 3);
    compiler_set_optimization(cs, 9);
    assert(cs->optimization_level == 3);
    compiler_set_optimization(cs, -1);
    assert(cs->optimization_level == 3);
    compiler_run_pass(cs, 3);
    compiler_run_pass(cs, 99);
    assert(cs->passes_completed == 3 && cs->warnings == 1 &&
           cs->errors == 0);

    for (int i = 0; i < 200; i++) compiler_run(cs);
    assert(cs->passes_completed == 3 && cs->warnings == 1);
    compiler_init(NULL);
    compiler_cleanup(NULL);
}

static void test_compiling(void) {
    compiling_init(compiling_module_state());
    CompilingState* cs = compiling_module_state();
    assert(cs->total_stages == 0 && cs->current_stage == 0);
    assert(strcmp(compiling_get_stage_name(cs), "idle") == 0);
    assert(sizeof(CompilingReportMsg) <= MAX_MESSAGE_SIZE);

    /* Begin/advance refused with no reported total. */
    compiling_begin(cs);
    assert(cs->current_stage == 0 && cs->started_at == 0);
    compiling_advance(cs);
    assert(cs->current_stage == 0);

    CompilingReportMsg good = good_compiling();
    Message msg = notify(&good, sizeof(good));
    assert(compiling_handle_message(&msg) == 0);
    assert(cs->current_stage == 2 && cs->total_stages == 6);
    assert(cs->stage_progress == 40 && cs->started_at == 1700000000);
    assert(strcmp(compiling_get_stage_name(cs), "parsing") == 0);

    Message bad = msg;
    bad.type = MSG_ERROR;
    assert(compiling_handle_message(&bad) == -1);
    bad = notify(&good, sizeof(good) - 1);
    assert(compiling_handle_message(&bad) == -1);

    CompilingReportMsg m = good;
    m.current_stage = 7; /* past the total */
    msg = notify(&m, sizeof(m));
    assert(compiling_handle_message(&msg) == -1);
    m = good;
    m.stage_progress = 101;
    msg = notify(&m, sizeof(m));
    assert(compiling_handle_message(&msg) == -1);
    m = good;
    m.error_halt = 2;
    msg = notify(&m, sizeof(m));
    assert(compiling_handle_message(&msg) == -1);
    m = good;
    m.started_at = -1;
    msg = notify(&m, sizeof(m));
    assert(compiling_handle_message(&msg) == -1);
    m = good;
    m.current_stage = 0; /* idle carrying progress/time */
    msg = notify(&m, sizeof(m));
    assert(compiling_handle_message(&msg) == -1);
    assert(cs->current_stage == 2 && cs->stage_progress == 40);

    /* Explicit advance only from a begun, unhalted stage. */
    compiling_advance(cs);
    assert(cs->current_stage == 3 && cs->stage_progress == 0);
    assert(strcmp(compiling_get_stage_name(cs), "analysis") == 0);
    cs->error_halt = 1;
    compiling_advance(cs);
    assert(cs->current_stage == 3);
    cs->error_halt = 0;
    compiling_advance(cs);
    compiling_advance(cs);
    compiling_advance(cs);
    assert(cs->current_stage == 6);
    assert(strcmp(compiling_get_stage_name(cs), "complete") == 0);
    compiling_advance(cs); /* already at the total */
    assert(cs->current_stage == 6);

    /* Begin stamps real time and restarts at stage 1. */
    compiling_begin(cs);
    assert(cs->current_stage == 1 && cs->started_at > 0);
    assert(strcmp(compiling_get_stage_name(cs), "lexing") == 0);

    for (int i = 0; i < 200; i++) compiling_run(cs);
    assert(cs->current_stage == 1);
    compiling_init(NULL);
    compiling_cleanup(NULL);
}

static int routed_value;
static int test_handler(int type, void* data, int size, void* user_data) {
    (void)user_data;
    assert(type == DISPATCH_INT && size == (int)sizeof(int));
    routed_value = *(int*)data;
    return 42;
}

static void test_dispatch(void) {
    dispatch_init(dispatch_module_state());
    DispatchState* ds = dispatch_module_state();
    assert(ds->entry_count == 0 && ds->dispatched_count == 0);
    assert(sizeof(DispatchReportMsg) <= MAX_MESSAGE_SIZE);

    DispatchReportMsg good = good_dispatch();
    Message msg = notify(&good, sizeof(good));
    assert(dispatch_handle_message(&msg) == 0);
    assert(ds->entry_count == 1 && ds->entries[0].handler == NULL);
    assert(ds->dispatched_count == 0);

    /* Reported but uncallable: route rejects, uncounted. */
    assert(dispatch_int(ds, "counter", 7) == -1);
    assert(ds->dispatched_count == 0);

    /* Duplicate report rejects; counters untouched. */
    assert(dispatch_handle_message(&msg) == -1);
    Message bad = msg;
    bad.type = MSG_SHUTDOWN;
    assert(dispatch_handle_message(&bad) == -1);
    bad = notify(&good, sizeof(good) - 1);
    assert(dispatch_handle_message(&bad) == -1);
    DispatchReportMsg m = good;
    m.type = 99;
    strcpy(m.port, "other");
    msg = notify(&m, sizeof(m));
    assert(dispatch_handle_message(&msg) == -1);
    m = good;
    m.port[0] = '\0';
    msg = notify(&m, sizeof(m));
    assert(dispatch_handle_message(&msg) == -1);
    m = good;
    memset(m.port, 'x', sizeof(m.port));
    msg = notify(&m, sizeof(m));
    assert(dispatch_handle_message(&msg) == -1);
    assert(ds->entry_count == 1 && ds->dispatched_count == 0);

    /* Explicit register completes the reported entry. */
    assert(dispatch_register(ds, DISPATCH_INT, "counter",
                             test_handler) == 0);
    assert(ds->entry_count == 1);
    assert(dispatch_int(ds, "counter", 7) == 42);
    assert(routed_value == 7 && ds->dispatched_count == 1);
    assert(ds->last_type == DISPATCH_INT);

    /* Duplicate callable registration and bad input reject. */
    assert(dispatch_register(ds, DISPATCH_INT, "counter",
                             test_handler) == -1);
    assert(dispatch_register(ds, 99, "x", test_handler) == -1);
    assert(dispatch_register(ds, DISPATCH_INT, "", test_handler) == -1);
    assert(dispatch_register(ds, DISPATCH_INT, "x", NULL) == -1);
    char long_port[40];
    memset(long_port, 'p', sizeof(long_port) - 1);
    long_port[sizeof(long_port) - 1] = '\0';
    assert(dispatch_register(ds, DISPATCH_INT, long_port,
                             test_handler) == -1);
    assert(ds->entry_count == 1);

    /* Unknown route and NULL string reject, uncounted. */
    assert(dispatch_int(ds, "missing", 1) == -1);
    assert(dispatch_str(ds, "counter", NULL) == -1);
    assert(dispatch_route(ds, DISPATCH_INT, "counter",
                          NULL, 4, NULL) == -1);
    assert(ds->dispatched_count == 1);

    /* Full table rejects by message and by API. */
    dispatch_init(ds);
    char port[16];
    for (int i = 0; i < DISPATCH_TABLE_SIZE; i++) {
        snprintf(port, sizeof(port), "p%d", i);
        assert(dispatch_register(ds, DISPATCH_INT, port,
                                 test_handler) == 0);
    }
    assert(dispatch_register(ds, DISPATCH_INT, "extra",
                             test_handler) == -1);
    msg = notify(&good, sizeof(good));
    assert(dispatch_handle_message(&msg) == -1);
    assert(ds->entry_count == DISPATCH_TABLE_SIZE);

    for (int i = 0; i < 200; i++) dispatch_run(ds);
    assert(ds->dispatched_count == 0);
    dispatch_init(NULL);
    dispatch_cleanup(NULL);
}

int main(void) {
    test_macro();
    test_macros();
    test_compile();
    test_compiler();
    test_compiling();
    test_dispatch();
    printf("build handler tests passed\n");
    return 0;
}
