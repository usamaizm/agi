/* Dummy-handler tranche 16: numeric-cluster handler contracts.
 * Accept records exactly; unknown types and malformed payloads
 * reject (-1) with state untouched; nothing fabricates a
 * count, bound, value, or average. */
#include "counter.h"
#include "clamp.h"
#include "int.h"
#include "integer.h"
#include "number.h"
#include "numbers.h"
#include "port.h"

#include <assert.h>
#include <limits.h>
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

static void test_counter(void) {
    counter_init(counter_module_state());
    CounterState* c = counter_module_state();
    /* No invented maximum or wrap policy. */
    assert(c->count == 0 && c->max == 0 && c->wrap_enabled == 0);
    CounterReportMsg good;
    memset(&good, 0, sizeof(good));
    good.count = 3;
    good.max = 5;
    good.wrap_enabled = 1;
    Message msg = notify(&good, sizeof(good));
    assert(counter_handle_message(&msg) == 0);
    assert(c->count == 3 && c->max == 5 && c->wrap_enabled == 1);

    CounterReportMsg bad = good;
    bad.count = 6;
    msg = notify(&bad, sizeof(bad));
    assert(counter_handle_message(&msg) == -1);
    bad = good; bad.count = -1;
    msg = notify(&bad, sizeof(bad));
    assert(counter_handle_message(&msg) == -1);
    bad = good; bad.max = -1;
    msg = notify(&bad, sizeof(bad));
    assert(counter_handle_message(&msg) == -1);
    bad = good; bad.wrap_enabled = 2;
    msg = notify(&bad, sizeof(bad));
    assert(counter_handle_message(&msg) == -1);
    msg = notify(&good, sizeof(good) - 1);
    assert(counter_handle_message(&msg) == -1);
    msg = notify(&good, sizeof(good));
    msg.type = MSG_REQUEST;
    assert(counter_handle_message(&msg) == -1);
    assert(counter_handle_message(NULL) == -1);
    assert(c->count == 3 && c->max == 5);

    counter_increment(c);
    assert(c->count == 4);
    counter_increment(c);
    counter_increment(c); /* wraps only because wrap is set */
    assert(c->count == 0);
    counter_decrement(c);
    assert(c->count == 5);
    c->wrap_enabled = 0;
    counter_increment(c); /* saturates, never wraps silently */
    assert(c->count == 5);
    c->count = 0;
    counter_decrement(c);
    assert(c->count == 0);
    assert(counter_get(c) == 0);
    counter_increment(NULL);
    counter_decrement(NULL);
    counter_init(NULL);
    counter_run(NULL);
    counter_cleanup(NULL);
    for (int i = 0; i < 200; i++) counter_run(c);
    assert(c->count == 0 && c->max == 5);
}

static void test_clamp(void) {
    clamp_init(clamp_module_state());
    ClampState* c = clamp_module_state();
    assert(c->clamp_count == 0);
    ClampReportMsg good;
    memset(&good, 0, sizeof(good));
    good.lo = 0;
    good.hi = 10;
    good.val = 42;
    good.result = 10;
    Message msg = notify(&good, sizeof(good));
    assert(clamp_handle_message(&msg) == 0);
    assert(c->clamp_count == 1 && c->last_lo == 0);
    assert(c->last_hi == 10 && c->last_val == 42);

    ClampReportMsg bad = good;
    bad.result = 42; /* not the clamped result */
    msg = notify(&bad, sizeof(bad));
    assert(clamp_handle_message(&msg) == -1);
    bad = good; bad.lo = 11; /* inverted range */
    msg = notify(&bad, sizeof(bad));
    assert(clamp_handle_message(&msg) == -1);
    msg = notify(&good, sizeof(good) - 1);
    assert(clamp_handle_message(&msg) == -1);
    msg = notify(&good, sizeof(good));
    msg.type = MSG_REQUEST;
    assert(clamp_handle_message(&msg) == -1);
    assert(clamp_handle_message(NULL) == -1);
    assert(c->clamp_count == 1 && c->last_val == 42);

    assert(clamp_int(-5, 0, 10) == 0);
    assert(clamp_int(5, 0, 10) == 5);
    assert(c->clamp_count == 3 && c->last_val == 5);
    /* Invalid range: unchanged and unrecorded. */
    assert(clamp_int(5, 10, 0) == 5);
    assert(c->clamp_count == 3);
    assert(clamp_float(2.5f, 0.0f, 1.0f) == 1.0f);
    assert(c->last_val_f == 2.5f && c->last_hi_f == 1.0f);
    assert(c->last_val == 5); /* no truncated float copy */
    assert(isnan(clamp_float(NAN, 0.0f, 1.0f)));
    assert(clamp_float(INFINITY, 0.0f, 1.0f) == INFINITY);
    assert(clamp_float(0.5f, 1.0f, 0.0f) == 0.5f);
    assert(c->clamp_count == 4);
    clamp_init(NULL);
    clamp_run(NULL);
    clamp_cleanup(NULL);
    for (int i = 0; i < 200; i++) clamp_run(c);
    assert(c->clamp_count == 4);
}

static void test_int(void) {
    int_init(int_module_state());
    IntState* s = int_module_state();
    assert(s->value == 0 && s->min == INT_MIN && s->max == INT_MAX);
    assert(strcmp(s->label, "int") == 0);
    IntReportMsg good;
    memset(&good, 0, sizeof(good));
    good.value = 7;
    good.min = -10;
    good.max = 10;
    good.overflow_count = 2;
    memcpy(good.label, "gauge", sizeof("gauge"));
    Message msg = notify(&good, sizeof(good));
    assert(int_handle_message(&msg) == 0);
    assert(s->value == 7 && s->min == -10 && s->max == 10);
    assert(s->overflow_count == 2 && strcmp(s->label, "gauge") == 0);

    IntReportMsg bad = good;
    bad.value = 11;
    msg = notify(&bad, sizeof(bad));
    assert(int_handle_message(&msg) == -1);
    bad = good; bad.min = 11;
    msg = notify(&bad, sizeof(bad));
    assert(int_handle_message(&msg) == -1);
    bad = good; bad.overflow_count = -1;
    msg = notify(&bad, sizeof(bad));
    assert(int_handle_message(&msg) == -1);
    bad = good; memset(bad.label, 0, sizeof(bad.label));
    msg = notify(&bad, sizeof(bad));
    assert(int_handle_message(&msg) == -1);
    bad = good; bad.label[10] = 'x'; /* nonzero padding */
    msg = notify(&bad, sizeof(bad));
    assert(int_handle_message(&msg) == -1);
    bad = good; memset(bad.label, 'a', sizeof(bad.label));
    msg = notify(&bad, sizeof(bad));
    assert(int_handle_message(&msg) == -1);
    msg = notify(&good, sizeof(good) - 1);
    assert(int_handle_message(&msg) == -1);
    msg = notify(&good, sizeof(good));
    msg.type = MSG_REQUEST;
    assert(int_handle_message(&msg) == -1);
    assert(int_handle_message(NULL) == -1);
    assert(s->value == 7 && s->overflow_count == 2);

    int_add(s, 5); /* saturates at max, counted */
    assert(s->value == 10 && s->overflow_count == 3);
    int_sub(s, 25);
    assert(s->value == -10 && s->overflow_count == 4);
    int_set(s, 99);
    assert(s->value == 10 && s->overflow_count == 5);
    /* Range the value would fall outside rejects whole. */
    int_set_range(s, 20, 30);
    assert(s->min == -10 && s->max == 10 && s->value == 10);
    int_set_range(s, 30, 20);
    assert(s->min == -10 && s->max == 10);
    int_set_range(s, 0, 10);
    assert(s->min == 0 && s->max == 10);
    /* Subtracting INT_MIN must not negate it. */
    int_init(s);
    int_sub(s, INT_MIN);
    assert(s->value == INT_MAX && s->overflow_count == 1);
    int_add(s, INT_MIN);
    assert(s->value == -1);
    assert(int_get(s) == -1);
    int_set(NULL, 1);
    int_add(NULL, 1);
    int_sub(NULL, 1);
    int_set_range(NULL, 0, 1);
    int_init(NULL);
    int_run(NULL);
    int_cleanup(NULL);
    for (int i = 0; i < 200; i++) int_run(s);
    assert(s->value == -1);
}

static void test_integer(void) {
    integer_init(integer_module_state());
    IntegerState* s = integer_module_state();
    assert(s->value == 0 && s->min == INT64_MIN && s->max == INT64_MAX);
    IntegerReportMsg good;
    memset(&good, 0, sizeof(good));
    good.value = -7;
    good.min = -100;
    good.max = 100;
    good.precision = 3;
    good.overflow_count = 1;
    good.flags = 5;
    Message msg = notify(&good, sizeof(good));
    assert(integer_handle_message(&msg) == 0);
    assert(s->value == -7 && s->min == -100 && s->max == 100);
    assert(s->precision == 3 && s->overflow_count == 1 && s->flags == 5);

    IntegerReportMsg bad = good;
    bad.value = 101;
    msg = notify(&bad, sizeof(bad));
    assert(integer_handle_message(&msg) == -1);
    bad = good; bad.min = 101;
    msg = notify(&bad, sizeof(bad));
    assert(integer_handle_message(&msg) == -1);
    bad = good; bad.precision = -1;
    msg = notify(&bad, sizeof(bad));
    assert(integer_handle_message(&msg) == -1);
    bad = good; bad.overflow_count = -1;
    msg = notify(&bad, sizeof(bad));
    assert(integer_handle_message(&msg) == -1);
    msg = notify(&good, sizeof(good) - 1);
    assert(integer_handle_message(&msg) == -1);
    msg = notify(&good, sizeof(good));
    msg.type = MSG_REQUEST;
    assert(integer_handle_message(&msg) == -1);
    assert(integer_handle_message(NULL) == -1);
    assert(s->value == -7 && s->overflow_count == 1);

    integer_add(s, 200);
    assert(s->value == 100 && s->overflow_count == 2);
    integer_multiply(s, 3);
    assert(s->value == 100 && s->overflow_count == 3);
    integer_set(s, -4);
    integer_multiply(s, 3);
    assert(s->value == -12 && integer_get(s) == -12);
    integer_set(NULL, 1);
    integer_add(NULL, 1);
    integer_multiply(NULL, 2);
    integer_init(NULL);
    integer_run(NULL);
    integer_cleanup(NULL);
    for (int i = 0; i < 200; i++) integer_run(s);
    assert(s->value == -12);
}

static void test_number(void) {
    number_init(number_module_state());
    NumberState* s = number_module_state();
    assert(s->type == 0 && s->value.i == 0);
    NumberReportMsg good;
    memset(&good, 0, sizeof(good));
    good.type = 1;
    good.f = 2.5f;
    good.convert_count = 4;
    memcpy(good.label, "ratio", sizeof("ratio"));
    Message msg = notify(&good, sizeof(good));
    assert(number_handle_message(&msg) == 0);
    assert(s->type == 1 && s->value.f == 2.5f);
    assert(s->convert_count == 4 && strcmp(s->label, "ratio") == 0);

    NumberReportMsg bad = good;
    bad.type = 2;
    msg = notify(&bad, sizeof(bad));
    assert(number_handle_message(&msg) == -1);
    bad = good; bad.f = NAN;
    msg = notify(&bad, sizeof(bad));
    assert(number_handle_message(&msg) == -1);
    bad = good; bad.f = INFINITY;
    msg = notify(&bad, sizeof(bad));
    assert(number_handle_message(&msg) == -1);
    bad = good; bad.i = 1; /* unused field must be 0 */
    msg = notify(&bad, sizeof(bad));
    assert(number_handle_message(&msg) == -1);
    bad = good; bad.type = 0; bad.i = 3; /* f nonzero for int */
    msg = notify(&bad, sizeof(bad));
    assert(number_handle_message(&msg) == -1);
    bad = good; bad.convert_count = -1;
    msg = notify(&bad, sizeof(bad));
    assert(number_handle_message(&msg) == -1);
    bad = good; bad.label[9] = 'x';
    msg = notify(&bad, sizeof(bad));
    assert(number_handle_message(&msg) == -1);
    msg = notify(&good, sizeof(good) - 1);
    assert(number_handle_message(&msg) == -1);
    msg = notify(&good, sizeof(good));
    msg.type = MSG_REQUEST;
    assert(number_handle_message(&msg) == -1);
    assert(number_handle_message(NULL) == -1);
    assert(s->type == 1 && s->value.f == 2.5f);

    assert(number_get_int(s) == 2 && s->convert_count == 5);
    number_set_float(s, NAN); /* not recorded */
    assert(s->type == 1 && s->value.f == 2.5f);
    number_set_float(s, 1e30f);
    assert(number_get_int(s) == INT_MAX); /* saturates, no UB */
    number_set_float(s, -1e30f);
    assert(number_get_int(s) == INT_MIN);
    number_set_int(s, 7);
    assert(number_get_type(s) == 0 && number_get_float(s) == 7.0f);
    number_set_int(NULL, 1);
    number_set_float(NULL, 1.0f);
    number_init(NULL);
    number_run(NULL);
    number_cleanup(NULL);
    for (int i = 0; i < 200; i++) number_run(s);
    assert(s->type == 0 && s->value.i == 7);
}

static void test_numbers(void) {
    numbers_init(numbers_module_state());
    NumbersState* s = numbers_module_state();
    assert(s->count == 0 && s->total == 0.0f);
    /* Empty-table statistics are unreported, not 0. */
    assert(isnan(numbers_avg(s)));
    assert(isnan(numbers_min(s)));
    assert(isnan(numbers_max(s)));
    assert(isnan(numbers_get(s, 0)));
    assert(numbers_sum(s) == 0.0f);

    NumbersAppendMsg good;
    memset(&good, 0, sizeof(good));
    good.value = 1.5f;
    Message msg = notify(&good, sizeof(good));
    assert(numbers_handle_message(&msg) == 0);
    good.value = 2.5f;
    msg = notify(&good, sizeof(good));
    assert(numbers_handle_message(&msg) == 0);
    assert(s->count == 2 && s->total == 4.0f);
    assert(strcmp(s->last_op, "add") == 0);

    good.value = NAN;
    msg = notify(&good, sizeof(good));
    assert(numbers_handle_message(&msg) == -1);
    good.value = INFINITY;
    msg = notify(&good, sizeof(good));
    assert(numbers_handle_message(&msg) == -1);
    good.value = 1.0f;
    msg = notify(&good, sizeof(good) - 1);
    assert(numbers_handle_message(&msg) == -1);
    msg = notify(&good, sizeof(good));
    msg.type = MSG_REQUEST;
    assert(numbers_handle_message(&msg) == -1);
    assert(numbers_handle_message(NULL) == -1);
    assert(s->count == 2 && s->total == 4.0f);

    assert(numbers_get(s, 0) == 1.5f && numbers_get(s, 1) == 2.5f);
    assert(isnan(numbers_get(s, 2)));
    assert(numbers_sum(s) == 4.0f);
    assert(numbers_avg(s) == 2.0f);
    assert(numbers_min(s) == 1.5f && numbers_max(s) == 2.5f);
    assert(numbers_add(s, NAN) == -1 && s->count == 2);
    /* A total that would stop being finite rejects. */
    numbers_clear(s);
    assert(s->count == 0 && s->total == 0.0f);
    assert(numbers_add(s, 3.0e38f) == 0);
    assert(numbers_add(s, 3.0e38f) == -1 && s->count == 1);
    numbers_clear(s);
    for (int i = 0; i < MAX_NUMBERS; i++) {
        assert(numbers_add(s, 1.0f) == i);
    }
    good.value = 1.0f;
    msg = notify(&good, sizeof(good));
    assert(numbers_handle_message(&msg) == -1); /* full */
    assert(s->count == MAX_NUMBERS && s->total == (float)MAX_NUMBERS);
    numbers_init(NULL);
    numbers_run(NULL);
    numbers_cleanup(NULL);
    for (int i = 0; i < 200; i++) numbers_run(s);
    assert(s->count == MAX_NUMBERS);
}

int main(void) {
    test_counter();
    test_clamp();
    test_int();
    test_integer();
    test_number();
    test_numbers();
    puts("numeric handler tests passed");
    return 0;
}
