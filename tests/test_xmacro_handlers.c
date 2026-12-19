/* Dummy-handler tranche 34: xmacro-cluster handler
 * contracts. Accept records exactly; unknown types and
 * malformed payloads reject (-1) with state untouched;
 * nothing fabricates a value, sum, product, magnitude,
 * entry, paste, or stringification, and nothing is set,
 * updated, defined, expanded, pasted, or stringified by
 * message. */
#include "x.h"
#include "x_y.h"
#include "x_y_z.h"
#include "x_y_z_t.h"
#include "x_macro.h"
#include "token_paste.h"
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

static void test_x(void) {
    assert(sizeof(XReportMsg) <= MAX_MESSAGE_SIZE);
    XState* s = x_module_state();
    x_init(s);
    assert(s->value == 0 && s->calls == 0 && s->label[0] == '\0');

    XReportMsg good;
    memset(&good, 0, sizeof(good));
    good.value = 42;
    good.calls = 3;
    strcpy(good.label, "answer");
    Message msg = notify(&good, sizeof(good));
    assert(x_handle_message(&msg) == 0);
    assert(s->value == 42 && s->calls == 3);
    assert(strcmp(s->label, "answer") == 0);

    XReportMsg bad = good;
    bad.calls = -1;
    msg = notify(&bad, sizeof(bad));
    assert(x_handle_message(&msg) == -1);
    bad = good;
    memset(bad.label, 'a', sizeof(bad.label)); /* unterminated */
    msg = notify(&bad, sizeof(bad));
    assert(x_handle_message(&msg) == -1);
    bad = good;
    bad.label[10] = 'z'; /* garbage after the NUL */
    msg = notify(&bad, sizeof(bad));
    assert(x_handle_message(&msg) == -1);
    assert(s->value == 42 && s->calls == 3);
    reject_all_types(x_handle_message, &good, sizeof(good));

    /* Explicit set is exact and counted once; ticking is not. */
    x_set(s, 7);
    assert(x_get(s) == 7 && s->calls == 4);
    for (int i = 0; i < 200; i++) x_run(s);
    assert(s->value == 7 && s->calls == 4);
    assert(x_get(NULL) == -1);
    x_set(NULL, 1);
    x_init(NULL);
    x_cleanup(s);
    assert(s->value == 0 && s->calls == 0 && s->label[0] == '\0');
}

static void test_x_y(void) {
    assert(sizeof(XYReportMsg) <= MAX_MESSAGE_SIZE);
    XYState* s = x_y_module_state();
    x_y_init(s);
    assert(s->updates == 0 && s->sum == 0 && s->product == 0);

    XYReportMsg good;
    memset(&good, 0, sizeof(good));
    good.x = 6;
    good.y = -7;
    good.sum = -1;
    good.product = -42;
    good.updates = 2;
    Message msg = notify(&good, sizeof(good));
    assert(x_y_handle_message(&msg) == 0);
    assert(s->x == 6 && s->y == -7 && s->updates == 2);
    assert(x_y_sum(s) == -1 && x_y_product(s) == -42);

    XYReportMsg bad = good;
    bad.sum = 0; /* not the exact derived sum */
    msg = notify(&bad, sizeof(bad));
    assert(x_y_handle_message(&msg) == -1);
    bad = good;
    bad.product = 42;
    msg = notify(&bad, sizeof(bad));
    assert(x_y_handle_message(&msg) == -1);
    bad = good;
    bad.updates = -1;
    msg = notify(&bad, sizeof(bad));
    assert(x_y_handle_message(&msg) == -1);
    assert(s->x == 6 && s->updates == 2);
    reject_all_types(x_y_handle_message, &good, sizeof(good));

    /* Derived values are exact on set, not only after a tick. */
    x_y_set(s, 3, 4);
    assert(s->sum == 7 && s->product == 12 && s->updates == 3);
    /* Overflowing derivations refuse, state untouched. */
    x_y_set(s, INT_MAX, 1);
    assert(s->x == 3 && s->updates == 3);
    x_y_set(s, INT_MAX, 2);
    assert(s->x == 3 && s->updates == 3);
    for (int i = 0; i < 200; i++) x_y_run(s);
    assert(s->sum == 7 && s->updates == 3);
    assert(x_y_sum(NULL) == -1 && x_y_product(NULL) == -1);
    x_y_init(NULL);
    x_y_cleanup(s);
    assert(s->updates == 0 && s->x == 0);
}

static void test_x_y_z(void) {
    assert(sizeof(XYZReportMsg) <= MAX_MESSAGE_SIZE);
    XYZState* s = x_y_z_module_state();
    x_y_z_init(s);
    assert(s->updates == 0 && s->magnitude == 0);

    XYZReportMsg good;
    memset(&good, 0, sizeof(good));
    good.x = 3;
    good.y = 4;
    good.z = 12;
    good.magnitude = 13;
    good.updates = 1;
    Message msg = notify(&good, sizeof(good));
    assert(x_y_z_handle_message(&msg) == 0);
    assert(s->magnitude == 13 && s->updates == 1);

    XYZReportMsg bad = good;
    bad.magnitude = 12; /* not the exact magnitude */
    msg = notify(&bad, sizeof(bad));
    assert(x_y_z_handle_message(&msg) == -1);
    bad = good;
    bad.updates = -1;
    msg = notify(&bad, sizeof(bad));
    assert(x_y_z_handle_message(&msg) == -1);
    assert(s->magnitude == 13 && s->updates == 1);
    reject_all_types(x_y_z_handle_message, &good, sizeof(good));

    x_y_z_set(s, 1, 2, 2);
    assert(s->magnitude == 3 && s->updates == 2);
    /* A magnitude past INT_MAX refuses instead of wrapping. */
    x_y_z_set(s, INT_MAX, INT_MAX, INT_MAX);
    assert(s->x == 1 && s->magnitude == 3 && s->updates == 2);
    for (int i = 0; i < 200; i++) x_y_z_run(s);
    assert(s->magnitude == 3 && s->updates == 2);
    assert(x_y_z_magnitude(NULL) == -1);
    x_y_z_init(NULL);
    x_y_z_cleanup(s);
    assert(s->updates == 0 && s->magnitude == 0);
}

static void test_x_y_z_t(void) {
    assert(sizeof(XYZTReportMsg) <= MAX_MESSAGE_SIZE);
    XYZTState* s = x_y_z_t_module_state();
    x_y_z_t_init(s);
    assert(s->updates == 0 && s->sum == 0);

    XYZTReportMsg good;
    memset(&good, 0, sizeof(good));
    good.x = 1;
    good.y = 2;
    good.z = 3;
    good.t = 4;
    good.sum = 10;
    good.updates = 5;
    Message msg = notify(&good, sizeof(good));
    assert(x_y_z_t_handle_message(&msg) == 0);
    assert(s->sum == 10 && s->updates == 5);

    XYZTReportMsg bad = good;
    bad.sum = 11;
    msg = notify(&bad, sizeof(bad));
    assert(x_y_z_t_handle_message(&msg) == -1);
    bad = good;
    bad.updates = -1;
    msg = notify(&bad, sizeof(bad));
    assert(x_y_z_t_handle_message(&msg) == -1);
    assert(s->sum == 10 && s->updates == 5);
    reject_all_types(x_y_z_t_handle_message, &good, sizeof(good));

    x_y_z_t_set(s, -1, -2, -3, -4);
    assert(s->sum == -10 && s->updates == 6);
    x_y_z_t_set(s, INT_MAX, 1, 0, 0);
    assert(s->x == -1 && s->updates == 6);
    for (int i = 0; i < 200; i++) x_y_z_t_run(s);
    assert(s->sum == -10 && s->updates == 6);
    assert(x_y_z_t_sum(NULL) == -1);
    x_y_z_t_init(NULL);
    x_y_z_t_cleanup(s);
    assert(s->updates == 0 && s->sum == 0);
}

static void test_x_macro(void) {
    assert(sizeof(XMacroReportMsg) <= MAX_MESSAGE_SIZE);
    XMacroState* s = x_macro_module_state();
    x_macro_init(s);
    assert(s->entry_count == 0 && s->expansion_count == 0);

    XMacroReportMsg good;
    memset(&good, 0, sizeof(good));
    strcpy(good.macro_name, "COLORS");
    strcpy(good.entry, "red");
    Message msg = notify(&good, sizeof(good));
    assert(x_macro_handle_message(&msg) == 0);
    assert(s->entry_count == 1);
    assert(strcmp(s->current_macro, "COLORS") == 0);
    assert(strcmp(s->entries[0], "red") == 0);
    assert(s->expansion_count == 0); /* nothing expanded */

    /* Duplicate entry rejects instead of double-counting. */
    assert(x_macro_handle_message(&msg) == -1);
    /* A different macro than the recorded one rejects. */
    XMacroReportMsg bad = good;
    strcpy(bad.macro_name, "SHAPES");
    strcpy(bad.entry, "round");
    msg = notify(&bad, sizeof(bad));
    assert(x_macro_handle_message(&msg) == -1);
    bad = good;
    bad.entry[0] = '\0';
    msg = notify(&bad, sizeof(bad));
    assert(x_macro_handle_message(&msg) == -1);
    bad = good;
    memset(bad.entry, 'a', sizeof(bad.entry));
    msg = notify(&bad, sizeof(bad));
    assert(x_macro_handle_message(&msg) == -1);
    bad = good;
    strcpy(bad.entry, "blue");
    bad.entry[10] = 'z';
    msg = notify(&bad, sizeof(bad));
    assert(x_macro_handle_message(&msg) == -1);
    assert(s->entry_count == 1);
    reject_all_types(x_macro_handle_message, &good, sizeof(good));

    strcpy(good.entry, "blue");
    msg = notify(&good, sizeof(good));
    assert(x_macro_handle_message(&msg) == 0);
    assert(s->entry_count == 2 && x_macro_count(s) == 2);

    /* Expansion is whole or refused, never truncated. */
    char out[64];
    memset(out, 'x', sizeof(out));
    assert(x_macro_expand(s, NULL, out, 5) == -1);
    assert(out[0] == 'x' && s->expansion_count == 0);
    int n = x_macro_expand(s, "!", out, (int)sizeof(out));
    assert(n == 11);
    assert(strcmp(out, "red!\nblue!\n") == 0);
    assert(s->expansion_count == 1);
    assert(x_macro_expand(NULL, NULL, out, 64) == -1);
    assert(x_macro_expand(s, NULL, NULL, 64) == -1);
    assert(x_macro_count(NULL) == -1);

    /* Define rejects truncation/clamping, state untouched. */
    const char* entries[] = {"one", "two"};
    const char* dup[] = {"one", "one"};
    const char* with_null[] = {"one", NULL};
    char long_name[80];
    memset(long_name, 'm', sizeof(long_name) - 1);
    long_name[sizeof(long_name) - 1] = '\0';
    assert(x_macro_define(s, long_name, entries, 2) == -1);
    assert(x_macro_define(s, "M", entries, 0) == -1);
    assert(x_macro_define(s, "M", entries,
                          MAX_GENERATED_ENTRIES + 1) == -1);
    assert(x_macro_define(s, "M", dup, 2) == -1);
    assert(x_macro_define(s, "M", with_null, 2) == -1);
    assert(x_macro_define(s, "", entries, 2) == -1);
    assert(s->entry_count == 2);
    assert(strcmp(s->current_macro, "COLORS") == 0);

    assert(x_macro_define(s, "NUMS", entries, 2) == 0);
    assert(s->entry_count == 2);
    assert(strcmp(s->current_macro, "NUMS") == 0);
    assert(strcmp(s->entries[0], "one") == 0);
    assert(s->expansion_count == 1); /* cumulative, exact */
    for (int i = 0; i < 200; i++) x_macro_run(s);
    assert(s->entry_count == 2 && s->expansion_count == 1);
    x_macro_init(NULL);
    x_macro_cleanup(s);
    assert(s->entry_count == 0 && s->current_macro[0] == '\0');
    assert(x_macro_expand(s, NULL, out, 64) == -1);
}

static void test_token_paste(void) {
    assert(sizeof(TokenPasteReportMsg) <= MAX_MESSAGE_SIZE);
    TokenPasteState* s = token_paste_module_state();
    token_paste_init(s);
    assert(s->paste_count == 0 && s->stringify_count == 0);
    assert(s->last_stringified[0] == '\0');
    assert(s->expanded_value == 0);

    TokenPasteReportMsg good;
    memset(&good, 0, sizeof(good));
    good.paste_count = 2;
    good.stringify_count = 1;
    good.expanded_value = 14241;
    strcpy(good.last_stringified, "var_42 = 4242");
    Message msg = notify(&good, sizeof(good));
    assert(token_paste_handle_message(&msg) == 0);
    assert(s->paste_count == 2 && s->stringify_count == 1);
    assert(s->expanded_value == 14241);
    assert(strcmp(s->last_stringified, "var_42 = 4242") == 0);
    assert(token_paste_count(s) == 2);

    TokenPasteReportMsg bad = good;
    bad.paste_count = -1;
    msg = notify(&bad, sizeof(bad));
    assert(token_paste_handle_message(&msg) == -1);
    bad = good;
    bad.last_stringified[0] = '\0'; /* stringified but unreported */
    msg = notify(&bad, sizeof(bad));
    assert(token_paste_handle_message(&msg) == -1);
    memset(&bad, 0, sizeof(bad));
    bad.expanded_value = 9; /* nothing pasted, yet a value */
    msg = notify(&bad, sizeof(bad));
    assert(token_paste_handle_message(&msg) == -1);
    bad = good;
    memset(bad.last_stringified, 'a',
           sizeof(bad.last_stringified));
    msg = notify(&bad, sizeof(bad));
    assert(token_paste_handle_message(&msg) == -1);
    assert(s->paste_count == 2 && s->expanded_value == 14241);
    reject_all_types(token_paste_handle_message, &good,
                     sizeof(good));

    /* Stringify is the value's decimal text, combine exact. */
    assert(strcmp(token_paste_stringify(42), "42") == 0);
    assert(strcmp(token_paste_stringify(-7), "-7") == 0);
    assert(token_paste_combine(20, 22) == 42);
    assert(token_paste_combine(INT_MAX, 1) == INT_MAX);
    assert(token_paste_combine(INT_MIN, -1) == INT_MIN);
    assert(token_paste_count(NULL) == -1);
    for (int i = 0; i < 200; i++) token_paste_run(s);
    assert(s->paste_count == 2 && s->stringify_count == 1);
    token_paste_init(NULL);
    token_paste_cleanup(s);
    assert(s->paste_count == 0 && s->expanded_value == 0);
}

int main(void) {
    test_x();
    test_x_y();
    test_x_y_z();
    test_x_y_z_t();
    test_x_macro();
    test_token_paste();
    printf("test_xmacro_handlers: ok\n");
    return 0;
}
