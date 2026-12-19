/* Dummy-handler tranche 26: lexical-cluster handler
 * contracts. Accept records exactly; unknown types and
 * malformed payloads reject (-1) with state untouched;
 * nothing fabricates a token, position, weight, scan,
 * hit, or transition, and nothing is tokenized, scanned,
 * or transitioned by message. */
#include "token.h"
#include "tokens.h"
#include "scan.h"
#include "scanning.h"
#include "enum.h"
#include "switch.h"
#include "port.h"

#include <assert.h>
#include <math.h>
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

static TokenReportMsg good_token(void) {
    TokenReportMsg m;
    memset(&m, 0, sizeof(m));
    strcpy(m.text, "identifier");
    m.type = 3;
    m.position = 42;
    m.weight = 0.5f;
    m.token_id = 7;
    m.usage_count = 2;
    return m;
}

static ScanReportMsg good_scan(void) {
    ScanReportMsg m;
    memset(&m, 0, sizeof(m));
    strcpy(m.label, "beacon");
    m.confidence = 90;
    m.found = 1;
    m.scan_time = 1700000000;
    return m;
}

static ScanningReportMsg good_scanning(void) {
    ScanningReportMsg m;
    memset(&m, 0, sizeof(m));
    strcpy(m.pattern, "error:");
    m.hit_count = 4;
    m.last_result = 1;
    return m;
}

static EnumReportMsg good_enum(void) {
    EnumReportMsg m;
    memset(&m, 0, sizeof(m));
    strcpy(m.name, "RED");
    m.value = 1;
    return m;
}

static SwitchReportMsg good_switch(void) {
    SwitchReportMsg m;
    memset(&m, 0, sizeof(m));
    strcpy(m.name, "running");
    m.state_id = 2;
    m.current_state = 2;
    m.previous_state = 1;
    m.transition_count = 5;
    return m;
}

static void test_token(void) {
    token_init(token_module_state());
    TokenState* ts = token_module_state();
    assert(ts->token_id == 0);
    assert(sizeof(TokenReportMsg) <= MAX_MESSAGE_SIZE);

    TokenReportMsg good = good_token();
    Message msg = notify(&good, sizeof(good));
    assert(token_handle_message(&msg) == 0);
    assert(strcmp(ts->t.text, "identifier") == 0);
    assert(ts->t.type == 3 && ts->t.position == 42);
    assert(ts->t.weight == 0.5f);
    assert(ts->token_id == 7 && ts->usage_count == 2);

    /* Unknown type and wrong size reject, state untouched. */
    Message bad = msg;
    bad.type = MSG_REQUEST;
    assert(token_handle_message(&bad) == -1);
    bad = notify(&good, sizeof(good) - 1);
    assert(token_handle_message(&bad) == -1);
    assert(token_handle_message(NULL) == -1);
    assert(ts->token_id == 7);

    /* Malformed payloads reject, state untouched. */
    TokenReportMsg m = good;
    m.type = -1;
    msg = notify(&m, sizeof(m));
    assert(token_handle_message(&msg) == -1);
    m = good;
    m.position = -1;
    msg = notify(&m, sizeof(m));
    assert(token_handle_message(&msg) == -1);
    m = good;
    m.weight = -0.5f;
    msg = notify(&m, sizeof(m));
    assert(token_handle_message(&msg) == -1);
    m = good;
    m.weight = NAN;
    msg = notify(&m, sizeof(m));
    assert(token_handle_message(&msg) == -1);
    m = good;
    m.usage_count = -1;
    msg = notify(&m, sizeof(m));
    assert(token_handle_message(&msg) == -1);
    m = good;
    m.text[20] = 'x'; /* nonzero padding */
    msg = notify(&m, sizeof(m));
    assert(token_handle_message(&msg) == -1);
    m = good;
    memset(m.text, 'a', sizeof(m.text)); /* unterminated */
    msg = notify(&m, sizeof(m));
    assert(token_handle_message(&msg) == -1);
    assert(strcmp(ts->t.text, "identifier") == 0 && ts->token_id == 7);

    /* An empty report carries nothing; a partial one rejects. */
    TokenReportMsg empty;
    memset(&empty, 0, sizeof(empty));
    msg = notify(&empty, sizeof(empty));
    assert(token_handle_message(&msg) == 0);
    assert(ts->token_id == 0 && ts->t.text[0] == '\0');
    empty.usage_count = 1;
    msg = notify(&empty, sizeof(empty));
    assert(token_handle_message(&msg) == -1);

    /* Explicit set records exactly, invents no position,
     * weight, or usage, and rejects over-long text. */
    token_init(ts);
    assert(token_set(ts, "hello", 1) == 1);
    assert(strcmp(ts->t.text, "hello") == 0 && ts->t.type == 1);
    assert(ts->t.position == 0 && ts->t.weight == 0.0f);
    assert(token_usage(ts) == 0);
    char long_text[MAX_TOKEN_TEXT + 8];
    memset(long_text, 'a', sizeof(long_text) - 1);
    long_text[sizeof(long_text) - 1] = '\0';
    assert(token_set(ts, long_text, 1) == -1);
    assert(token_set(ts, "", 1) == -1);
    assert(token_set(ts, "x", -1) == -1);
    assert(token_set(NULL, "x", 1) == -1);
    assert(strcmp(ts->t.text, "hello") == 0 && ts->token_id == 1);
    token_init(NULL);
    token_run(NULL);
    token_cleanup(NULL);
    for (int i = 0; i < 200; i++) token_run(ts);
    assert(ts->token_id == 1 && token_usage(ts) == 0);
}

static void test_tokens(void) {
    tokens_init(tokens_module_state());
    TokensState* ts = tokens_module_state();
    assert(ts->count == 0 && ts->max_capacity == MAX_TOKENS);

    TokenReportMsg good = good_token();
    Message msg = notify(&good, sizeof(good));
    assert(tokens_handle_message(&msg) == 0);
    assert(ts->count == 1 && ts->total_processed == 1);
    assert(strcmp(ts->tokens[0].text, "identifier") == 0);
    assert(ts->tokens[0].position == 42);

    /* Exact duplicate rejects instead of double-counting. */
    assert(tokens_handle_message(&msg) == -1);
    assert(ts->count == 1 && ts->total_processed == 1);

    /* Same text at another position is a real second token. */
    TokenReportMsg m = good;
    m.position = 43;
    m.token_id = 8;
    msg = notify(&m, sizeof(m));
    assert(tokens_handle_message(&msg) == 0);
    assert(ts->count == 2 && ts->total_processed == 2);

    /* Empty and malformed reports reject, state untouched. */
    TokenReportMsg empty;
    memset(&empty, 0, sizeof(empty));
    msg = notify(&empty, sizeof(empty));
    assert(tokens_handle_message(&msg) == -1);
    m = good;
    m.weight = INFINITY;
    msg = notify(&m, sizeof(m));
    assert(tokens_handle_message(&msg) == -1);
    Message bad = notify(&good, sizeof(good));
    bad.type = MSG_REQUEST;
    assert(tokens_handle_message(&bad) == -1);
    assert(ts->count == 2);

    /* Explicit add records exactly and invents nothing. */
    assert(tokens_add(ts, "world", 2) == 2);
    assert(ts->tokens[2].position == 0);
    assert(ts->tokens[2].weight == 0.0f);
    assert(ts->total_processed == 3);
    char long_text[MAX_TOKEN_TEXT + 8];
    memset(long_text, 'a', sizeof(long_text) - 1);
    long_text[sizeof(long_text) - 1] = '\0';
    assert(tokens_add(ts, long_text, 1) == -1);
    assert(tokens_add(ts, "", 1) == -1);
    assert(tokens_add(ts, "x", -1) == -1);
    assert(tokens_find(ts, "world") == 2);
    assert(tokens_find(ts, "absent") == -1);
    assert(tokens_get(ts, 3) == NULL);
    tokens_clear(ts);
    assert(ts->count == 0 && ts->total_processed == 3);

    /* Full table rejects. */
    for (int i = 0; i < MAX_TOKENS; i++) {
        char text[16];
        snprintf(text, sizeof(text), "t%d", i);
        assert(tokens_add(ts, text, 1) == i);
    }
    assert(tokens_add(ts, "overflow", 1) == -1);
    msg = notify(&good, sizeof(good));
    assert(tokens_handle_message(&msg) == -1);
    tokens_init(NULL);
    tokens_run(NULL);
    tokens_cleanup(NULL);
    for (int i = 0; i < 200; i++) tokens_run(ts);
    assert(ts->count == MAX_TOKENS);
}

static void test_scan(void) {
    scan_init(scan_module_state());
    ScanState* ss = scan_module_state();
    assert(ss->result_count == 0 && ss->scan_interval == 0);
    assert(scan_success_rate(ss) == -1.0f);
    assert(sizeof(ScanReportMsg) <= MAX_MESSAGE_SIZE);

    ScanReportMsg good = good_scan();
    Message msg = notify(&good, sizeof(good));
    assert(scan_handle_message(&msg) == 0);
    assert(ss->result_count == 1);
    assert(strcmp(ss->results[0].label, "beacon") == 0);
    assert(ss->results[0].found == 1);
    assert(ss->results[0].confidence == 90);
    assert(ss->total_scans == 1 && ss->successful_scans == 1);
    assert(ss->failed_scans == 0);
    assert(ss->last_scan_time == 1700000000);
    assert(scan_success_rate(ss) == 1.0f);

    /* Duplicate label rejects; counters stay exact. */
    assert(scan_handle_message(&msg) == -1);
    ScanReportMsg m = good;
    strcpy(m.label, "missing");
    m.found = 0;
    m.confidence = 10;
    m.scan_time = 1700000100;
    msg = notify(&m, sizeof(m));
    assert(scan_handle_message(&msg) == 0);
    assert(ss->total_scans == 2 && ss->successful_scans == 1);
    assert(ss->failed_scans == 1);
    assert(ss->last_scan_time == 1700000100);
    assert(scan_success_rate(ss) == 0.5f);

    /* Malformed payloads reject, state untouched. */
    m = good;
    strcpy(m.label, "other");
    m.confidence = 101;
    msg = notify(&m, sizeof(m));
    assert(scan_handle_message(&msg) == -1);
    m.confidence = 50;
    m.found = 2;
    msg = notify(&m, sizeof(m));
    assert(scan_handle_message(&msg) == -1);
    m.found = 1;
    m.scan_time = -1;
    msg = notify(&m, sizeof(m));
    assert(scan_handle_message(&msg) == -1);
    m = good;
    strcpy(m.label, "other");
    m.label[20] = 'x';
    msg = notify(&m, sizeof(m));
    assert(scan_handle_message(&msg) == -1);
    Message bad = notify(&good, sizeof(good));
    bad.type = MSG_REQUEST;
    assert(scan_handle_message(&bad) == -1);
    assert(ss->result_count == 2 && ss->total_scans == 2);

    /* Registering a target is not a scan; executing is
     * refused and fabricates no found result. */
    assert(scan_add_target(ss, "target") == 2);
    assert(ss->total_scans == 2);
    assert(scan_add_target(ss, "target") == -1);
    assert(scan_add_target(ss, "") == -1);
    char long_label[MAX_SCAN_LABEL + 8];
    memset(long_label, 'a', sizeof(long_label) - 1);
    long_label[sizeof(long_label) - 1] = '\0';
    assert(scan_add_target(ss, long_label) == -1);
    assert(scan_execute(ss, "target", 99) == -1);
    assert(ss->results[2].found == 0);
    assert(ss->total_scans == 2 && ss->successful_scans == 1);
    assert(scan_get_result(ss, 3) == NULL);
    scan_init(NULL);
    scan_run(NULL);
    scan_cleanup(NULL);
    for (int i = 0; i < 200; i++) scan_run(ss);
    assert(ss->total_scans == 2);
}

static void test_scanning(void) {
    scanning_init(scanning_module_state());
    ScanningState* ss = scanning_module_state();
    assert(ss->pattern_count == 0 && ss->scan_speed == 0);
    assert(sizeof(ScanningReportMsg) <= MAX_MESSAGE_SIZE);

    ScanningReportMsg good = good_scanning();
    Message msg = notify(&good, sizeof(good));
    assert(scanning_handle_message(&msg) == 0);
    assert(ss->pattern_count == 1 && ss->total_hits == 4);
    assert(scanning_hit_count(ss, "error:") == 4);

    /* Duplicate pattern rejects; total stays exact. */
    assert(scanning_handle_message(&msg) == -1);
    ScanningReportMsg m = good;
    strcpy(m.pattern, "warn:");
    m.hit_count = 0;
    m.last_result = 0;
    msg = notify(&m, sizeof(m));
    assert(scanning_handle_message(&msg) == 0);
    assert(ss->pattern_count == 2 && ss->total_hits == 4);

    /* Malformed payloads reject, state untouched. */
    m = good;
    strcpy(m.pattern, "info:");
    m.hit_count = -1;
    msg = notify(&m, sizeof(m));
    assert(scanning_handle_message(&msg) == -1);
    m.hit_count = 0;
    m.last_result = 1; /* a hit with no hits is incoherent */
    msg = notify(&m, sizeof(m));
    assert(scanning_handle_message(&msg) == -1);
    m.hit_count = 1;
    m.last_result = 2;
    msg = notify(&m, sizeof(m));
    assert(scanning_handle_message(&msg) == -1);
    Message bad = notify(&good, sizeof(good));
    bad.type = MSG_REQUEST;
    assert(scanning_handle_message(&bad) == -1);
    assert(ss->pattern_count == 2 && ss->total_hits == 4);

    /* Explicit registration is exact; scanning is refused
     * and fabricates no hits. */
    assert(scanning_add_pattern(ss, "debug:") == 2);
    assert(scanning_add_pattern(ss, "debug:") == -1);
    assert(scanning_add_pattern(ss, "") == -1);
    char long_pattern[MAX_PATTERN_TEXT + 8];
    memset(long_pattern, 'a', sizeof(long_pattern) - 1);
    long_pattern[sizeof(long_pattern) - 1] = '\0';
    assert(scanning_add_pattern(ss, long_pattern) == -1);
    assert(scanning_scan_once(ss) == -1);
    assert(scanning_scan_continuous(ss, 1) == -1);
    assert(ss->continuous_mode == 0);
    assert(ss->total_hits == 4);
    assert(scanning_hit_count(ss, "debug:") == 0);
    assert(scanning_hit_count(ss, "absent") == -1);
    scanning_init(NULL);
    scanning_run(NULL);
    scanning_cleanup(NULL);
    for (int i = 0; i < 200; i++) scanning_run(ss);
    assert(ss->total_hits == 4);
}

static void test_enum(void) {
    enum_init(enum_module_state());
    EnumState* es = enum_module_state();
    assert(es->count == 0 && es->last_lookup == -1);
    assert(sizeof(EnumReportMsg) <= MAX_MESSAGE_SIZE);

    EnumReportMsg good = good_enum();
    Message msg = notify(&good, sizeof(good));
    assert(enum_handle_message(&msg) == 0);
    assert(es->count == 1 && enum_lookup(es, "RED") == 1);
    assert(es->last_lookup == 0);

    /* Duplicate name rejects instead of shadowing; an alias
     * value under another name is allowed. */
    assert(enum_handle_message(&msg) == -1);
    EnumReportMsg m = good;
    strcpy(m.name, "CRIMSON");
    msg = notify(&m, sizeof(m));
    assert(enum_handle_message(&msg) == 0);
    assert(es->count == 2);

    /* Malformed payloads reject, state untouched. */
    m = good;
    strcpy(m.name, "GREEN");
    m.name[20] = 'x';
    msg = notify(&m, sizeof(m));
    assert(enum_handle_message(&msg) == -1);
    m = good;
    memset(m.name, 0, sizeof(m.name));
    m.value = 2;
    msg = notify(&m, sizeof(m));
    assert(enum_handle_message(&msg) == -1);
    Message bad = notify(&good, sizeof(good));
    bad.type = MSG_REQUEST;
    assert(enum_handle_message(&bad) == -1);
    assert(es->count == 2);

    /* Explicit register/lookup/reverse are exact. */
    enum_register(es, "BLUE", 3);
    enum_register(es, "BLUE", 9); /* duplicate: no shadow */
    assert(enum_count(es) == 3);
    assert(enum_lookup(es, "BLUE") == 3);
    assert(enum_lookup(es, "absent") == -1);
    assert(es->last_lookup == -1); /* no stale hit */
    char long_name[ENUM_NAME_MAX + 8];
    memset(long_name, 'a', sizeof(long_name) - 1);
    long_name[sizeof(long_name) - 1] = '\0';
    enum_register(es, long_name, 4);
    enum_register(es, "", 4);
    assert(enum_count(es) == 3);
    char out[ENUM_NAME_MAX];
    assert(enum_reverse(es, 1, out, sizeof(out)) == 0);
    assert(strcmp(out, "RED") == 0);
    strcpy(out, "keep");
    assert(enum_reverse(es, 3, out, 3) == -1); /* too small */
    assert(strcmp(out, "keep") == 0);
    assert(enum_reverse(es, 99, out, sizeof(out)) == -1);
    assert(enum_reverse(es, 1, out, 0) == -1);
    enum_init(NULL);
    enum_run(NULL);
    enum_cleanup(NULL);
    for (int i = 0; i < 200; i++) enum_run(es);
    assert(enum_count(es) == 3);
}

static void test_switch(void) {
    switch_init(switch_module_state());
    SwitchState* ss = switch_module_state();
    assert(ss->current_state == 0 && ss->previous_state == -1);
    assert(sizeof(SwitchReportMsg) <= MAX_MESSAGE_SIZE);

    SwitchReportMsg good = good_switch();
    Message msg = notify(&good, sizeof(good));
    assert(switch_handle_message(&msg) == 0);
    assert(ss->current_state == 2 && ss->previous_state == 1);
    assert(ss->transition_count == 5);
    char out[STATE_NAME_MAX];
    assert(switch_get_name(ss, 2, out, sizeof(out)) == 0);
    assert(strcmp(out, "running") == 0);

    /* A name bound to another state rejects. */
    SwitchReportMsg m = good;
    m.state_id = 3;
    msg = notify(&m, sizeof(m));
    assert(switch_handle_message(&msg) == -1);
    assert(ss->current_state == 2);

    /* Malformed payloads reject, state untouched. */
    m = good;
    m.current_state = SWITCH_MAX_STATES;
    msg = notify(&m, sizeof(m));
    assert(switch_handle_message(&msg) == -1);
    m = good;
    m.previous_state = m.current_state;
    msg = notify(&m, sizeof(m));
    assert(switch_handle_message(&msg) == -1);
    m = good;
    m.transition_count = 0; /* but previous is set */
    msg = notify(&m, sizeof(m));
    assert(switch_handle_message(&msg) == -1);
    m = good;
    m.name[20] = 'x';
    msg = notify(&m, sizeof(m));
    assert(switch_handle_message(&msg) == -1);
    Message bad = notify(&good, sizeof(good));
    bad.type = MSG_REQUEST;
    assert(switch_handle_message(&bad) == -1);
    assert(ss->transition_count == 5);

    /* Explicit transitions are exact; a non-transition is
     * never counted. */
    switch_set(ss, 2);
    assert(ss->transition_count == 5 && ss->previous_state == 1);
    switch_set(ss, 4);
    assert(ss->current_state == 4 && ss->previous_state == 2);
    assert(ss->transition_count == 6);
    switch_set(ss, -1);
    switch_set(ss, SWITCH_MAX_STATES);
    assert(ss->current_state == 4 && ss->transition_count == 6);
    switch_add_state(ss, 4, "paused");
    switch_add_state(ss, 5, "paused"); /* bound elsewhere */
    assert(switch_get_name(ss, 5, out, sizeof(out)) == -1);
    char long_name[STATE_NAME_MAX + 8];
    memset(long_name, 'a', sizeof(long_name) - 1);
    long_name[sizeof(long_name) - 1] = '\0';
    switch_add_state(ss, 5, long_name);
    assert(switch_get_name(ss, 5, out, sizeof(out)) == -1);
    strcpy(out, "keep");
    assert(switch_get_name(ss, 4, out, 3) == -1);
    assert(strcmp(out, "keep") == 0);
    switch_init(NULL);
    switch_run(NULL);
    switch_cleanup(NULL);
    for (int i = 0; i < 200; i++) switch_run(ss);
    assert(ss->current_state == 4 && ss->transition_count == 6);
}

int main(void) {
    test_token();
    test_tokens();
    test_scan();
    test_scanning();
    test_enum();
    test_switch();
    printf("test_lexical_handlers: ok\n");
    return 0;
}
