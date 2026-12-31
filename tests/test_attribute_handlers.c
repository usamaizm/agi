/* Dummy-handler tranche 29: attribute-cluster handler
 * contracts. Accept records exactly; unknown types and
 * malformed payloads reject (-1) with state untouched;
 * nothing fabricates a declaration, check, format,
 * override, path, or category, and nothing is declared,
 * checked, formatted, installed, called, or classified
 * by message. */
#include "unused.h"
#include "must_check.h"
#include "format.h"
#include "weak.h"
#include "path_hint.h"
#include "case_range.h"
#include "port.h"

#include <assert.h>
#include <limits.h>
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

static void test_unused(void) {
    UnusedState* us = unused_module_state();
    unused_init(us);
    UnusedReportMsg good;
    memset(&good, 0, sizeof(good));
    good.unreferenced_count = 1;
    good.referenced_count = 2;
    good.total_decls = 3;
    strcpy(good.last_label, "referenced_fn");
    Message msg = notify(&good, sizeof(good));
    assert(unused_handle_message(&msg) == 0);
    assert(us->unreferenced_count == 1);
    assert(us->referenced_count == 2 && us->total_decls == 3);
    assert(strcmp(us->last_label, "referenced_fn") == 0);

    UnusedReportMsg bad = good;
    bad.total_decls = 4; /* not the exact sum */
    msg = notify(&bad, sizeof(bad));
    assert(unused_handle_message(&msg) == -1);
    bad = good;
    bad.referenced_count = -1;
    bad.total_decls = 0;
    msg = notify(&bad, sizeof(bad));
    assert(unused_handle_message(&msg) == -1);
    bad = good;
    bad.last_label[20] = 'x'; /* garbage past the NUL */
    msg = notify(&bad, sizeof(bad));
    assert(unused_handle_message(&msg) == -1);
    bad = good;
    memset(bad.last_label, 'a', sizeof(bad.last_label));
    msg = notify(&bad, sizeof(bad)); /* unterminated */
    assert(unused_handle_message(&msg) == -1);
    assert(us->total_decls == 3); /* untouched */
    reject_all_types(unused_handle_message, &good, sizeof(good));

    /* Empty report is coherent. */
    UnusedReportMsg empty;
    memset(&empty, 0, sizeof(empty));
    msg = notify(&empty, sizeof(empty));
    assert(unused_handle_message(&msg) == 0);
    assert(us->total_decls == 0 && us->last_label[0] == '\0');
    empty.last_label[0] = 'x'; /* label with no decls */
    msg = notify(&empty, sizeof(empty));
    assert(unused_handle_message(&msg) == -1);

    assert(unused_referenced_fn(5) == 10);
    assert(unused_referenced_fn(INT_MAX) == INT_MAX);
    assert(unused_referenced_fn(INT_MIN) == INT_MIN);
    unused_init(NULL); /* no dereference */
    unused_cleanup(us);
    assert(us->total_decls == 0);
}

static void test_must_check(void) {
    MustCheckState* ms = must_check_module_state();
    must_check_init(ms);
    MustCheckReportMsg good = {3, 2, 1, 19};
    Message msg = notify(&good, sizeof(good));
    assert(must_check_handle_message(&msg) == 0);
    assert(ms->calls_made == 3 && ms->results_used == 2);
    assert(ms->results_ignored == 1 && ms->last_result == 19);
    assert(must_check_used_count(ms) == 2);
    assert(must_check_ignored_count(ms) == 1);

    MustCheckReportMsg bad = good;
    bad.calls_made = 4;
    msg = notify(&bad, sizeof(bad));
    assert(must_check_handle_message(&msg) == -1);
    bad = good;
    bad.results_ignored = -1;
    msg = notify(&bad, sizeof(bad));
    assert(must_check_handle_message(&msg) == -1);
    assert(ms->calls_made == 3);
    reject_all_types(must_check_handle_message, &good,
                     sizeof(good));

    MustCheckReportMsg empty = {0, 0, 0, 0};
    msg = notify(&empty, sizeof(empty));
    assert(must_check_handle_message(&msg) == 0);
    empty.last_result = 1; /* result with no calls */
    msg = notify(&empty, sizeof(empty));
    assert(must_check_handle_message(&msg) == -1);

    assert(must_check_compute(3, 4) == 19);
    assert(must_check_compute(INT_MAX, INT_MAX) == INT_MAX);
    assert(must_check_compute(INT_MIN, INT_MAX) == INT_MIN);
    assert(must_check_validate("hello") == 5);
    assert(must_check_validate("") == -1);
    assert(must_check_validate(NULL) == -1);
    assert(must_check_allocate(16) == 16);
    assert(must_check_allocate(0) == -1);
    assert(must_check_allocate(-5) == -1);
    assert(must_check_used_count(NULL) == -1);
    assert(must_check_ignored_count(NULL) == -1);
    must_check_init(NULL);
    must_check_cleanup(ms);
    assert(ms->calls_made == 0);
}

static void test_format(void) {
    FormatState* fs = format_module_state();
    format_init(fs);
    FormatReportMsg good;
    memset(&good, 0, sizeof(good));
    good.format_count = 4;
    good.warning_count = 1;
    strcpy(good.last_fmt, "value=%d");
    Message msg = notify(&good, sizeof(good));
    assert(format_handle_message(&msg) == 0);
    assert(fs->format_count == 4 && fs->warning_count == 1);
    assert(strcmp(fs->last_fmt, "value=%d") == 0);

    FormatReportMsg bad = good;
    bad.warning_count = 5; /* more warnings than formats */
    msg = notify(&bad, sizeof(bad));
    assert(format_handle_message(&msg) == -1);
    bad = good;
    bad.format_count = -1;
    msg = notify(&bad, sizeof(bad));
    assert(format_handle_message(&msg) == -1);
    bad = good;
    bad.last_fmt[20] = 'x';
    msg = notify(&bad, sizeof(bad));
    assert(format_handle_message(&msg) == -1);
    assert(fs->format_count == 4);
    reject_all_types(format_handle_message, &good, sizeof(good));

    FormatReportMsg empty;
    memset(&empty, 0, sizeof(empty));
    msg = notify(&empty, sizeof(empty));
    assert(format_handle_message(&msg) == 0);
    strcpy(empty.last_fmt, "x"); /* fmt with no formats */
    msg = notify(&empty, sizeof(empty));
    assert(format_handle_message(&msg) == -1);

#ifdef __GNUC__
    format_init(fs);
    assert(format_log(fs, "n=%d", 7) == 3);
    assert(fs->format_count == 1 && fs->warning_count == 0);
    assert(strcmp(fs->last_fmt, "n=%d") == 0);
    char buf[4];
    assert(format_snprintf(fs, buf, sizeof(buf),
                           "abcdef") == 6);
    assert(strcmp(buf, "abc") == 0);
    assert(fs->format_count == 2 && fs->warning_count == 1);
    assert(format_log(fs, NULL) == -1); /* counts nothing */
    assert(format_snprintf(fs, NULL, 4, "x") == -1);
    assert(fs->format_count == 2);
    /* A format too long to record whole is not
     * truncated into last_fmt. */
    char long_fmt[200];
    long_fmt[0] = '%';
    long_fmt[1] = 's';
    memset(long_fmt + 2, 'a', sizeof(long_fmt) - 3);
    long_fmt[sizeof(long_fmt) - 1] = '\0';
    /* Intentionally non-literal: exercises last_fmt
     * handling for a runtime format string. */
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wformat-nonliteral"
    assert(format_log(fs, long_fmt, "") == 197);
#pragma GCC diagnostic pop
    assert(fs->last_fmt[0] == '\0');
#endif
    format_init(NULL);
    format_cleanup(fs);
    assert(fs->format_count == 0 && fs->last_fmt[0] == '\0');
}

static void test_weak(void) {
    WeakState* ws = weak_module_state();
    weak_init(ws);
    WeakReportMsg good;
    memset(&good, 0, sizeof(good));
    good.override_count = 1;
    good.default_count = 2;
    strcpy(good.last_symbol, "handler_v2");
    Message msg = notify(&good, sizeof(good));
    assert(weak_handle_message(&msg) == 0);
    assert(ws->override_count == 1 && ws->default_count == 2);
    assert(strcmp(ws->last_symbol, "handler_v2") == 0);

    WeakReportMsg bad = good;
    bad.override_count = 0; /* symbol with no override */
    msg = notify(&bad, sizeof(bad));
    assert(weak_handle_message(&msg) == -1);
    bad = good;
    bad.last_symbol[0] = '\0'; /* override with no symbol */
    msg = notify(&bad, sizeof(bad));
    assert(weak_handle_message(&msg) == -1);
    bad = good;
    bad.default_count = -1;
    msg = notify(&bad, sizeof(bad));
    assert(weak_handle_message(&msg) == -1);
    bad = good;
    bad.last_symbol[20] = 'x';
    msg = notify(&bad, sizeof(bad));
    assert(weak_handle_message(&msg) == -1);
    assert(ws->override_count == 1);
    reject_all_types(weak_handle_message, &good, sizeof(good));

    WeakReportMsg empty;
    memset(&empty, 0, sizeof(empty));
    msg = notify(&empty, sizeof(empty));
    assert(weak_handle_message(&msg) == 0);
    empty.default_count = 1; /* default calls, no symbol */
    msg = notify(&empty, sizeof(empty));
    assert(weak_handle_message(&msg) == 0);

#ifdef __GNUC__
    weak_init(ws);
    weak_install(ws, "strong_handler");
    assert(ws->override_count == 1);
    assert(strcmp(ws->last_symbol, "strong_handler") == 0);
    weak_install(ws, NULL);
    weak_install(ws, "");
    char long_symbol[80];
    memset(long_symbol, 's', sizeof(long_symbol) - 1);
    long_symbol[sizeof(long_symbol) - 1] = '\0';
    weak_install(ws, long_symbol); /* never truncated */
    assert(ws->override_count == 1);
    assert(strcmp(ws->last_symbol, "strong_handler") == 0);
    /* The weak default fails; that invents no override. */
    assert(weak_call_default(ws, "ping") == -1);
    assert(ws->default_count == 1 && ws->override_count == 1);
    assert(weak_get_count(ws) == 1);
    assert(weak_get_count(NULL) == -1);
#endif
    weak_init(NULL);
    weak_cleanup(ws);
    assert(ws->override_count == 0 && ws->last_symbol[0] == '\0');
}

static void test_path_hint(void) {
    PathHintState* ps = path_hint_module_state();
    path_hint_init(ps);
    PathHintReportMsg good = {3, 1, 2, 1, 5116};
    Message msg = notify(&good, sizeof(good));
    assert(path_hint_handle_message(&msg) == 0);
    assert(ps->hot_calls == 3 && ps->cold_calls == 1);
    assert(ps->inline_calls == 2 && ps->noinline_calls == 1);
    assert(ps->last_value == 5116);

    PathHintReportMsg bad = good;
    bad.cold_calls = -1;
    msg = notify(&bad, sizeof(bad));
    assert(path_hint_handle_message(&msg) == -1);
    assert(ps->hot_calls == 3);
    reject_all_types(path_hint_handle_message, &good,
                     sizeof(good));

    PathHintReportMsg empty = {0, 0, 0, 0, 0};
    msg = notify(&empty, sizeof(empty));
    assert(path_hint_handle_message(&msg) == 0);
    empty.last_value = 1; /* value with no calls */
    msg = notify(&empty, sizeof(empty));
    assert(path_hint_handle_message(&msg) == -1);

    assert(path_hot_compute(5) == 36);
    assert(path_hot_compute(-1) == 0);
    assert(path_hot_compute(INT_MAX) == INT_MAX);
    assert(path_inline_add(10, 20) == 30);
    assert(path_inline_add(INT_MAX, 1) == INT_MAX);
    assert(path_inline_add(INT_MIN, -1) == INT_MIN);
    assert(path_noinline_slow(100) == 4950);
    assert(path_noinline_slow(0) == 0);
    assert(path_noinline_slow(-5) == 0);
    assert(path_noinline_slow(INT_MAX) == INT_MAX);
    assert(path_cold_error(NULL) == -1); /* prints nothing */
    path_hint_init(NULL);
    path_hint_cleanup(ps);
    assert(ps->hot_calls == 0 && ps->last_value == 0);
}

static void test_case_range(void) {
    CaseRangeState* crs = case_range_module_state();
    case_range_init(crs);
    CaseRangeReportMsg good;
    memset(&good, 0, sizeof(good));
    good.total_calls = 4;
    good.range_a_hits = 1;
    good.range_b_hits = 1;
    good.range_c_hits = 1;
    good.last_input = 200;
    strcpy(good.last_category, "other");
    Message msg = notify(&good, sizeof(good));
    assert(case_range_handle_message(&msg) == 0);
    assert(crs->total_calls == 4 && crs->range_a_hits == 1);
    assert(crs->last_input == 200);
    assert(strcmp(crs->last_category, "other") == 0);

    CaseRangeReportMsg bad = good;
    bad.range_a_hits = 4; /* hits exceed total */
    msg = notify(&bad, sizeof(bad));
    assert(case_range_handle_message(&msg) == -1);
    bad = good;
    strcpy(bad.last_category, "score"); /* wrong category */
    msg = notify(&bad, sizeof(bad));
    assert(case_range_handle_message(&msg) == -1);
    bad = good;
    bad.last_input = 5;
    strcpy(bad.last_category, "digit");
    bad.range_a_hits = 0; /* ranged last, no hit */
    msg = notify(&bad, sizeof(bad));
    assert(case_range_handle_message(&msg) == -1);
    bad = good;
    bad.last_category[10] = 'x';
    msg = notify(&bad, sizeof(bad));
    assert(case_range_handle_message(&msg) == -1);
    assert(crs->total_calls == 4);
    reject_all_types(case_range_handle_message, &good,
                     sizeof(good));

    CaseRangeReportMsg empty;
    memset(&empty, 0, sizeof(empty));
    msg = notify(&empty, sizeof(empty));
    assert(case_range_handle_message(&msg) == 0);
    empty.last_input = 5;
    msg = notify(&empty, sizeof(empty));
    assert(case_range_handle_message(&msg) == -1);

    case_range_init(crs);
    assert(strcmp(case_range_classify(crs, 5), "digit") == 0);
    assert(strcmp(case_range_classify(crs, 15), "teens") == 0);
    assert(strcmp(case_range_classify(crs, 42), "score") == 0);
    assert(strcmp(case_range_classify(crs, 200), "other") == 0);
    assert(strcmp(case_range_classify(crs, -1), "other") == 0);
    assert(crs->total_calls == 5 && crs->range_a_hits == 1);
    assert(crs->range_b_hits == 1 && crs->range_c_hits == 1);
    assert(strcmp(case_range_classify(NULL, 5), "error") == 0);
    case_range_init(NULL);
    case_range_cleanup(crs);
    assert(crs->total_calls == 0 && crs->last_category[0] == '\0');
}

static void test_no_drift(void) {
    unused_init(unused_module_state());
    must_check_init(must_check_module_state());
    format_init(format_module_state());
    weak_init(weak_module_state());
    path_hint_init(path_hint_module_state());
    case_range_init(case_range_module_state());
    for (int i = 0; i < 200; i++) {
        unused_run(unused_module_state());
        must_check_run(must_check_module_state());
        format_run(format_module_state());
        weak_run(weak_module_state());
        path_hint_run(path_hint_module_state());
        case_range_run(case_range_module_state());
    }
    assert(unused_module_state()->total_decls == 0);
    assert(must_check_module_state()->calls_made == 0);
    assert(format_module_state()->format_count == 0);
    assert(weak_module_state()->override_count == 0);
    assert(weak_module_state()->default_count == 0);
    assert(path_hint_module_state()->hot_calls == 0);
    assert(path_hint_module_state()->cold_calls == 0);
    assert(case_range_module_state()->total_calls == 0);
}

int main(void) {
    test_unused();
    test_must_check();
    test_format();
    test_weak();
    test_path_hint();
    test_case_range();
    test_no_drift();
    puts("attribute handler tests passed");
    return 0;
}
