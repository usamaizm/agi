/* Dummy-handler tranche 28: representation-cluster
 * handler contracts. Accept records exactly; unknown
 * types and malformed payloads reject (-1) with state
 * untouched; nothing fabricates a value, flag, complex
 * result, array, or buffer content, and nothing is set,
 * packed, computed, allocated, written, or read by
 * message. */
#include "value.h"
#include "values.h"
#include "bitfield.h"
#include "complex_numbers.h"
#include "flex_array.h"
#include "void_pointer.h"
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

static ValueReportMsg good_value(void) {
    ValueReportMsg m;
    memset(&m, 0, sizeof(m));
    m.last_field = 1;
    m.float_value = 2.5f;
    m.conversions = 3;
    return m;
}

static ValuesReportMsg good_values(void) {
    ValuesReportMsg m;
    memset(&m, 0, sizeof(m));
    m.a = 10;
    m.b = -20;
    m.last_access = 1;
    return m;
}

static BitfieldReportMsg good_bitfield(void) {
    BitfieldReportMsg m;
    memset(&m, 0, sizeof(m));
    m.flag_a = 1;
    m.flag_c = 1;
    m.count = 15;
    m.id = 42;
    return m;
}

static ComplexReportMsg good_complex(void) {
    ComplexReportMsg m;
    memset(&m, 0, sizeof(m));
    m.re = 3.0;
    m.im = 4.0;
    m.operations = 2;
    m.last_magnitude = hypot(3.0, 4.0);
    m.last_phase = atan2(4.0, 3.0);
    return m;
}

static FlexArrayReportMsg good_flex(void) {
    FlexArrayReportMsg m;
    memset(&m, 0, sizeof(m));
    m.length = 5;
    m.total_size = (int64_t)sizeof(FlexArrayInt) +
                   5 * (int64_t)sizeof(int);
    m.last_element = 50;
    m.creation_count = 1;
    return m;
}

static VoidPointerReportMsg good_void(void) {
    VoidPointerReportMsg m;
    memset(&m, 0, sizeof(m));
    m.writes = 3;
    m.reads = 2;
    m.last_offset = 60;
    return m;
}

static void test_value(void) {
    ValueState* vs = value_module_state();
    value_init(vs);
    assert(vs->last_field == -1 && vs->conversions == 0);
    assert(value_conversions(NULL) == -1);
    assert(value_get_int(NULL) == 0);
    assert(value_get_float(NULL) == 0.0f);
    value_set_int(NULL, 1);
    value_set_float(NULL, 1.0f);
    value_init(NULL);
    value_run(NULL);
    value_cleanup(NULL);

    /* Explicit sets count each set, same field included. */
    value_set_int(vs, 42);
    value_set_int(vs, 43);
    assert(vs->last_field == 0 && value_get_int(vs) == 43);
    assert(vs->conversions == 2);
    value_set_float(vs, 3.14f);
    assert(vs->last_field == 1 && value_get_float(vs) == 3.14f);
    assert(vs->conversions == 3);
    /* Non-finite float leaves state untouched. */
    value_set_float(vs, INFINITY);
    value_set_float(vs, NAN);
    assert(vs->last_field == 1 && value_get_float(vs) == 3.14f);
    assert(vs->conversions == 3);
    /* Overflow guard: no wrap, no apply. */
    vs->conversions = INT_MAX;
    value_set_int(vs, 7);
    assert(vs->last_field == 1 && vs->conversions == INT_MAX);

    ValueReportMsg good = good_value();
    Message msg = notify(&good, sizeof(good));
    assert(value_handle_message(&msg) == 0);
    assert(vs->last_field == 1 && value_get_float(vs) == 2.5f);
    assert(vs->conversions == 3);

    /* Int report and empty report record exactly. */
    ValueReportMsg intrep;
    memset(&intrep, 0, sizeof(intrep));
    intrep.last_field = 0;
    intrep.int_value = -9;
    intrep.conversions = 1;
    msg = notify(&intrep, sizeof(intrep));
    assert(value_handle_message(&msg) == 0);
    assert(vs->last_field == 0 && value_get_int(vs) == -9);
    ValueReportMsg empty;
    memset(&empty, 0, sizeof(empty));
    empty.last_field = -1;
    msg = notify(&empty, sizeof(empty));
    assert(value_handle_message(&msg) == 0);
    assert(vs->last_field == -1 && vs->conversions == 0);
    assert(value_get_int(vs) == 0);

    /* Rejections leave the accepted state untouched. */
    msg = notify(&good, sizeof(good));
    assert(value_handle_message(&msg) == 0);
    reject_all_types(value_handle_message, &good, sizeof(good));
    ValueReportMsg bad = good;
    bad.last_field = 2;
    msg = notify(&bad, sizeof(bad));
    assert(value_handle_message(&msg) == -1);
    bad = good; bad.last_field = -2;
    msg = notify(&bad, sizeof(bad));
    assert(value_handle_message(&msg) == -1);
    bad = good; bad.conversions = -1;
    msg = notify(&bad, sizeof(bad));
    assert(value_handle_message(&msg) == -1);
    bad = good; bad.conversions = 0;
    msg = notify(&bad, sizeof(bad));
    assert(value_handle_message(&msg) == -1);
    bad = good; bad.int_value = 1;
    msg = notify(&bad, sizeof(bad));
    assert(value_handle_message(&msg) == -1);
    bad = good; bad.float_value = INFINITY;
    msg = notify(&bad, sizeof(bad));
    assert(value_handle_message(&msg) == -1);
    bad = good; bad.float_value = NAN;
    msg = notify(&bad, sizeof(bad));
    assert(value_handle_message(&msg) == -1);
    bad = intrep; bad.float_value = 1.0f;
    msg = notify(&bad, sizeof(bad));
    assert(value_handle_message(&msg) == -1);
    bad = empty; bad.int_value = 1;
    msg = notify(&bad, sizeof(bad));
    assert(value_handle_message(&msg) == -1);
    bad = empty; bad.conversions = 1;
    msg = notify(&bad, sizeof(bad));
    assert(value_handle_message(&msg) == -1);
    assert(vs->last_field == 1 && value_get_float(vs) == 2.5f);
    assert(vs->conversions == 3);

    value_cleanup(vs);
    assert(vs->last_field == -1 && vs->conversions == 0);
}

static void test_values(void) {
    ValuesState* vs = values_module_state();
    values_init(vs);
    assert(vs->last_access == -1);
    assert(vs->value.ab.a == 0 && vs->value.ab.b == 0);
    values_init(NULL);
    values_run(NULL);
    values_cleanup(NULL);

    assert(values_set_ab(vs, 10, 20) == 0);
    assert(vs->last_access == 0);
    assert(values_set_xy(vs, 99, 88) == 0);
    assert(vs->last_access == 1);
    assert(values_get_raw(vs, 0) == 99);
    assert(values_get_raw(vs, 1) == 88);
    assert(values_set_ab(NULL, 1, 2) == -1);
    assert(values_get_raw(NULL, 0) == -1);
    assert(values_get_raw(vs, 2) == -1);

    ValuesReportMsg good = good_values();
    Message msg = notify(&good, sizeof(good));
    assert(values_handle_message(&msg) == 0);
    assert(vs->value.ab.a == 10 && vs->value.ab.b == -20);
    assert(vs->value.xy.x == 10 && vs->value.xy.y == -20);
    assert(vs->last_access == 1);

    ValuesReportMsg empty;
    memset(&empty, 0, sizeof(empty));
    empty.last_access = -1;
    msg = notify(&empty, sizeof(empty));
    assert(values_handle_message(&msg) == 0);
    assert(vs->last_access == -1 && vs->value.ab.a == 0);

    msg = notify(&good, sizeof(good));
    assert(values_handle_message(&msg) == 0);
    reject_all_types(values_handle_message, &good, sizeof(good));
    ValuesReportMsg bad = good;
    bad.last_access = 2;
    msg = notify(&bad, sizeof(bad));
    assert(values_handle_message(&msg) == -1);
    bad = good; bad.last_access = -2;
    msg = notify(&bad, sizeof(bad));
    assert(values_handle_message(&msg) == -1);
    bad = empty; bad.a = 1;
    msg = notify(&bad, sizeof(bad));
    assert(values_handle_message(&msg) == -1);
    bad = empty; bad.b = 1;
    msg = notify(&bad, sizeof(bad));
    assert(values_handle_message(&msg) == -1);
    assert(vs->value.ab.a == 10 && vs->value.ab.b == -20);
    assert(vs->last_access == 1);

    values_cleanup(vs);
    assert(vs->last_access == -1 && vs->value.ab.a == 0);
}

static void test_bitfield(void) {
    BitFieldState* bs = bitfield_module_state();
    bitfield_init(bs);
    assert(bs->size_bytes == (int)sizeof(BitField));
    assert(bs->bits_used == 16);
    assert(bitfield_get_flags(bs) == 0);
    assert(bitfield_get_flags(NULL) == -1);
    assert(bitfield_get_count(NULL) == UINT_MAX);
    bitfield_set_flags(NULL, 1, 1, 1);
    bitfield_init(NULL);
    bitfield_run(NULL);
    bitfield_cleanup(NULL);

    bitfield_set_flags(bs, 1, 0, 1);
    assert(bitfield_get_flags(bs) == 5);
    /* Non-0/1 flags are not coerced; state untouched. */
    bitfield_set_flags(bs, 2, 0, 0);
    bitfield_set_flags(bs, 0, -1, 0);
    bitfield_set_flags(bs, 0, 0, 99);
    assert(bitfield_get_flags(bs) == 5);
    assert(bitfield_set_count(bs, 31) == 0);
    assert(bitfield_get_count(bs) == 31);
    assert(bitfield_set_count(bs, 32) == -1);
    assert(bitfield_set_count(NULL, 1) == -1);
    assert(bitfield_get_count(bs) == 31);

    BitfieldReportMsg good = good_bitfield();
    Message msg = notify(&good, sizeof(good));
    assert(bitfield_handle_message(&msg) == 0);
    assert(bitfield_get_flags(bs) == 5);
    assert(bs->bf.count == 15 && bs->bf.id == 42);
    assert(bs->size_bytes == (int)sizeof(BitField));
    assert(bs->bits_used == 16);

    /* Empty report records all-zero fields. */
    BitfieldReportMsg empty;
    memset(&empty, 0, sizeof(empty));
    msg = notify(&empty, sizeof(empty));
    assert(bitfield_handle_message(&msg) == 0);
    assert(bitfield_get_flags(bs) == 0 && bs->bf.id == 0);

    msg = notify(&good, sizeof(good));
    assert(bitfield_handle_message(&msg) == 0);
    reject_all_types(bitfield_handle_message, &good, sizeof(good));
    BitfieldReportMsg bad = good;
    bad.flag_a = 2;
    msg = notify(&bad, sizeof(bad));
    assert(bitfield_handle_message(&msg) == -1);
    bad = good; bad.flag_b = -1;
    msg = notify(&bad, sizeof(bad));
    assert(bitfield_handle_message(&msg) == -1);
    bad = good; bad.flag_c = 7;
    msg = notify(&bad, sizeof(bad));
    assert(bitfield_handle_message(&msg) == -1);
    bad = good; bad.count = 32;
    msg = notify(&bad, sizeof(bad));
    assert(bitfield_handle_message(&msg) == -1);
    bad = good; bad.id = 256;
    msg = notify(&bad, sizeof(bad));
    assert(bitfield_handle_message(&msg) == -1);
    assert(bitfield_get_flags(bs) == 5);
    assert(bs->bf.count == 15 && bs->bf.id == 42);

    bitfield_cleanup(bs);
    assert(bitfield_get_flags(bs) == 0 && bs->bf.count == 0);
    assert(bs->bits_used == 16);
}

static void test_complex(void) {
    ComplexNumbersState* cs = complex_numbers_module_state();
    complex_numbers_init(cs);
    assert(cs->operations == 0 && cs->re == 0.0);
    assert(complex_numbers_operations(NULL) == -1);
    assert(complex_numbers_magnitude(NULL) == -1.0);
    assert(isnan(complex_numbers_phase(NULL)));
    complex_numbers_set(NULL, 1.0, 1.0);
    complex_numbers_init(NULL);
    complex_numbers_run(NULL);
    complex_numbers_cleanup(NULL);
    /* Module name matches its port name. */
    assert(strcmp(complex_numbers_module()->name,
                  "complex_numbers") == 0);

    complex_numbers_set(cs, 3.0, 4.0);
    assert(cs->operations == 1);
    assert(cs->last_magnitude == 5.0);
    assert(fabs(cs->last_phase - atan2(4.0, 3.0)) < 1e-12);
    /* Getters derive and count no operation. */
    assert(complex_numbers_magnitude(cs) == 5.0);
    assert(fabs(complex_numbers_phase(cs) - atan2(4.0, 3.0)) < 1e-12);
    assert(cs->operations == 1);
    /* Non-finite set leaves state untouched. */
    complex_numbers_set(cs, INFINITY, 0.0);
    complex_numbers_set(cs, 0.0, NAN);
    assert(cs->re == 3.0 && cs->im == 4.0 && cs->operations == 1);
    /* Overflow guard: no wrap, no apply. */
    cs->operations = INT_MAX;
    complex_numbers_set(cs, 1.0, 1.0);
    assert(cs->re == 3.0 && cs->operations == INT_MAX);

    ComplexReportMsg good = good_complex();
    Message msg = notify(&good, sizeof(good));
    assert(complex_numbers_handle_message(&msg) == 0);
    assert(cs->re == 3.0 && cs->im == 4.0 && cs->operations == 2);
    assert(cs->last_magnitude == hypot(3.0, 4.0));
    assert(cs->last_phase == atan2(4.0, 3.0));

    ComplexReportMsg empty;
    memset(&empty, 0, sizeof(empty));
    msg = notify(&empty, sizeof(empty));
    assert(complex_numbers_handle_message(&msg) == 0);
    assert(cs->operations == 0 && cs->re == 0.0);
    assert(cs->last_magnitude == 0.0 && cs->last_phase == 0.0);

    msg = notify(&good, sizeof(good));
    assert(complex_numbers_handle_message(&msg) == 0);
    reject_all_types(complex_numbers_handle_message,
                     &good, sizeof(good));
    ComplexReportMsg bad = good;
    bad.operations = -1;
    msg = notify(&bad, sizeof(bad));
    assert(complex_numbers_handle_message(&msg) == -1);
    bad = good; bad.re = INFINITY;
    msg = notify(&bad, sizeof(bad));
    assert(complex_numbers_handle_message(&msg) == -1);
    bad = good; bad.im = NAN;
    msg = notify(&bad, sizeof(bad));
    assert(complex_numbers_handle_message(&msg) == -1);
    bad = good; bad.last_magnitude = 6.0;
    msg = notify(&bad, sizeof(bad));
    assert(complex_numbers_handle_message(&msg) == -1);
    bad = good; bad.last_phase = 0.0;
    msg = notify(&bad, sizeof(bad));
    assert(complex_numbers_handle_message(&msg) == -1);
    bad = good; bad.last_magnitude = NAN;
    msg = notify(&bad, sizeof(bad));
    assert(complex_numbers_handle_message(&msg) == -1);
    bad = empty; bad.re = 1.0;
    msg = notify(&bad, sizeof(bad));
    assert(complex_numbers_handle_message(&msg) == -1);
    bad = empty; bad.last_phase = 0.5;
    msg = notify(&bad, sizeof(bad));
    assert(complex_numbers_handle_message(&msg) == -1);
    assert(cs->re == 3.0 && cs->operations == 2);

    complex_numbers_cleanup(cs);
    assert(cs->operations == 0 && cs->re == 0.0);
}

static void test_flex(void) {
    FlexArrayState* fs = flex_array_module_state();
    flex_array_init(fs);
    assert(fs->length == 0 && fs->total_size == 0);
    assert(fs->creation_count == 0);
    flex_array_init(NULL);
    flex_array_run(NULL);
    flex_array_cleanup(NULL);

    /* Exact sizes; non-positive counts claim no size. */
    assert(flex_array_sizeof(5) ==
           sizeof(FlexArrayInt) + 5 * sizeof(int));
    assert(flex_array_sizeof(1) ==
           sizeof(FlexArrayInt) + sizeof(int));
    assert(flex_array_sizeof(0) == 0);
    assert(flex_array_sizeof(-1) == 0);
    assert(flex_array_sizeof(INT_MIN) == 0);

    FlexArrayInt* arr = flex_array_create(5);
    assert(arr != NULL && arr->count == 5);
    for (int i = 0; i < 5; i++) assert(arr->data[i] == 0);
    arr->data[4] = 50;
    assert(flex_array_get(arr, 4) == 50);
    assert(flex_array_get(arr, 5) == -1);
    assert(flex_array_get(arr, -1) == -1);
    assert(flex_array_get(NULL, 0) == -1);
    assert(flex_array_free(arr) == 0);
    assert(flex_array_free(NULL) == -1);
    assert(flex_array_create(0) == NULL);
    assert(flex_array_create(-3) == NULL);

    FlexArrayReportMsg good = good_flex();
    Message msg = notify(&good, sizeof(good));
    assert(flex_array_handle_message(&msg) == 0);
    assert(fs->length == 5 && fs->last_element == 50);
    assert(fs->total_size == flex_array_sizeof(5));
    assert(fs->creation_count == 1);

    FlexArrayReportMsg empty;
    memset(&empty, 0, sizeof(empty));
    msg = notify(&empty, sizeof(empty));
    assert(flex_array_handle_message(&msg) == 0);
    assert(fs->length == 0 && fs->total_size == 0);
    /* Created-then-freed: length 0 with creations is
     * consistent and records exactly. */
    empty.creation_count = 2;
    msg = notify(&empty, sizeof(empty));
    assert(flex_array_handle_message(&msg) == 0);
    assert(fs->creation_count == 2 && fs->length == 0);

    msg = notify(&good, sizeof(good));
    assert(flex_array_handle_message(&msg) == 0);
    reject_all_types(flex_array_handle_message, &good, sizeof(good));
    FlexArrayReportMsg bad = good;
    bad.length = -1;
    msg = notify(&bad, sizeof(bad));
    assert(flex_array_handle_message(&msg) == -1);
    bad = good; bad.total_size += 1;
    msg = notify(&bad, sizeof(bad));
    assert(flex_array_handle_message(&msg) == -1);
    bad = good; bad.total_size = 0;
    msg = notify(&bad, sizeof(bad));
    assert(flex_array_handle_message(&msg) == -1);
    bad = good; bad.creation_count = 0;
    msg = notify(&bad, sizeof(bad));
    assert(flex_array_handle_message(&msg) == -1);
    bad = good; bad.creation_count = -1;
    msg = notify(&bad, sizeof(bad));
    assert(flex_array_handle_message(&msg) == -1);
    memset(&bad, 0, sizeof(bad));
    bad.total_size = 4;
    msg = notify(&bad, sizeof(bad));
    assert(flex_array_handle_message(&msg) == -1);
    memset(&bad, 0, sizeof(bad));
    bad.last_element = 1;
    msg = notify(&bad, sizeof(bad));
    assert(flex_array_handle_message(&msg) == -1);
    assert(fs->length == 5 && fs->creation_count == 1);
    assert(fs->total_size == flex_array_sizeof(5));

    flex_array_cleanup(fs);
    assert(fs->length == 0 && fs->creation_count == 0);
}

static void test_void(void) {
    VoidPointerState* vps = void_pointer_module_state();
    void_pointer_init(vps);
    assert(vps->writes == 0 && vps->reads == 0);
    assert(vps->last_offset == -1);
    void_pointer_init(NULL);
    void_pointer_run(NULL);
    void_pointer_cleanup(NULL);

    /* Unaligned int access is memcpy-safe. */
    assert(void_pointer_write(vps, 1, 0x12345678) != NULL);
    assert(vps->writes == 1 && vps->last_offset == 1);
    assert(void_pointer_read(vps, 1) == 0x12345678);
    assert(vps->reads == 1);
    /* Last whole-int offset is 60; 61..63 would run past
     * the 64-byte buffer and reject untouched. */
    assert(void_pointer_write(vps, 60, -7) != NULL);
    assert(void_pointer_read(vps, 60) == -7);
    int writes = vps->writes;
    int reads = vps->reads;
    assert(void_pointer_write(vps, 61, 1) == NULL);
    assert(void_pointer_write(vps, 63, 1) == NULL);
    assert(void_pointer_write(vps, -1, 1) == NULL);
    assert(void_pointer_write(NULL, 0, 1) == NULL);
    assert(void_pointer_read(vps, 61) == -1);
    assert(void_pointer_read(vps, 64) == -1);
    assert(void_pointer_read(vps, -1) == -1);
    assert(void_pointer_read(NULL, 0) == -1);
    assert(vps->writes == writes && vps->reads == reads);
    assert(vps->last_offset == 60);
    /* at() is pointer-only over the whole buffer. */
    assert(void_pointer_at(vps, 63) ==
           (void*)(vps->buffer + 63));
    assert(void_pointer_at(vps, 64) == NULL);
    assert(void_pointer_at(vps, -1) == NULL);
    assert(void_pointer_at(NULL, 0) == NULL);
    assert(vps->writes == writes && vps->reads == reads);
    /* Overflow guards: no wrap, no apply/count. */
    vps->writes = INT_MAX;
    assert(void_pointer_write(vps, 0, 1) == NULL);
    vps->reads = INT_MAX;
    assert(void_pointer_read(vps, 0) == -1);
    assert(vps->writes == INT_MAX && vps->reads == INT_MAX);

    VoidPointerReportMsg good = good_void();
    Message msg = notify(&good, sizeof(good));
    assert(void_pointer_handle_message(&msg) == 0);
    assert(vps->writes == 3 && vps->reads == 2);
    assert(vps->last_offset == 60);
    /* Buffer contents are unreported: zeroed, never
     * fabricated from the earlier explicit writes. */
    for (int i = 0; i < 64; i++) assert(vps->buffer[i] == 0);

    VoidPointerReportMsg empty;
    memset(&empty, 0, sizeof(empty));
    empty.last_offset = -1;
    msg = notify(&empty, sizeof(empty));
    assert(void_pointer_handle_message(&msg) == 0);
    assert(vps->writes == 0 && vps->last_offset == -1);

    msg = notify(&good, sizeof(good));
    assert(void_pointer_handle_message(&msg) == 0);
    reject_all_types(void_pointer_handle_message,
                     &good, sizeof(good));
    VoidPointerReportMsg bad = good;
    bad.writes = -1;
    msg = notify(&bad, sizeof(bad));
    assert(void_pointer_handle_message(&msg) == -1);
    bad = good; bad.reads = -1;
    msg = notify(&bad, sizeof(bad));
    assert(void_pointer_handle_message(&msg) == -1);
    bad = good; bad.last_offset = 61;
    msg = notify(&bad, sizeof(bad));
    assert(void_pointer_handle_message(&msg) == -1);
    bad = good; bad.last_offset = -1;
    msg = notify(&bad, sizeof(bad));
    assert(void_pointer_handle_message(&msg) == -1);
    bad = empty; bad.last_offset = 0;
    msg = notify(&bad, sizeof(bad));
    assert(void_pointer_handle_message(&msg) == -1);
    assert(vps->writes == 3 && vps->reads == 2);
    assert(vps->last_offset == 60);

    void_pointer_cleanup(vps);
    assert(vps->writes == 0 && vps->last_offset == -1);
}

static void test_no_drift(void) {
    ValueState* value = value_module_state();
    ValuesState* values = values_module_state();
    BitFieldState* bitfield = bitfield_module_state();
    ComplexNumbersState* complex = complex_numbers_module_state();
    FlexArrayState* flex = flex_array_module_state();
    VoidPointerState* vps = void_pointer_module_state();
    value_init(value);
    values_init(values);
    bitfield_init(bitfield);
    complex_numbers_init(complex);
    flex_array_init(flex);
    void_pointer_init(vps);
    for (int i = 0; i < 200; i++) {
        value_run(value);
        values_run(values);
        bitfield_run(bitfield);
        complex_numbers_run(complex);
        flex_array_run(flex);
        void_pointer_run(vps);
    }
    assert(value->last_field == -1 && value->conversions == 0);
    assert(values->last_access == -1);
    assert(values->value.ab.a == 0 && values->value.ab.b == 0);
    assert(bitfield_get_flags(bitfield) == 0);
    assert(bitfield->bf.count == 0 && bitfield->bf.id == 0);
    assert(complex->operations == 0 && complex->re == 0.0);
    assert(flex->length == 0 && flex->creation_count == 0);
    assert(vps->writes == 0 && vps->reads == 0);
    assert(vps->last_offset == -1);
}

int main(void) {
    test_value();
    test_values();
    test_bitfield();
    test_complex();
    test_flex();
    test_void();
    test_no_drift();
    puts("representation handler tests passed");
    return 0;
}
