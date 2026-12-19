/* Dummy-handler tranche 22: type-cluster handler
 * contracts. Accept records exactly; unknown types and
 * malformed payloads reject (-1) with state untouched;
 * nothing fabricates export, resolution, size, layout,
 * or a count, and nothing is resolved or laid out. */
#include "symbol.h"
#include "symbols.h"
#include "type.h"
#include "types.h"
#include "field.h"
#include "fields.h"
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

static SymbolReportMsg good_symbol(void) {
    SymbolReportMsg m;
    memset(&m, 0, sizeof(m));
    strcpy(m.name, "cognition_run");
    strcpy(m.kind, "function");
    strcpy(m.owner_module, "cognition");
    m.exported = 1;
    m.resolved = 0;
    return m;
}

static TypeReportMsg good_type(void) {
    TypeReportMsg m;
    memset(&m, 0, sizeof(m));
    strcpy(m.name, "Message");
    strcpy(m.kind, "struct");
    m.size_bytes = 272;
    m.pointer_depth = 1;
    m.is_const = 1;
    return m;
}

static FieldReportMsg good_field(void) {
    FieldReportMsg m;
    memset(&m, 0, sizeof(m));
    strcpy(m.name, "size");
    strcpy(m.type_name, "size_t");
    m.offset_bytes = 256;
    m.size_bytes = 8;
    m.mutable_flag = 1;
    return m;
}

static void test_symbol(void) {
    symbol_init(symbol_module_state());
    SymbolState* ss = symbol_module_state();
    assert(symbol_descriptor(ss) == NULL);
    assert(sizeof(SymbolReportMsg) <= MAX_MESSAGE_SIZE);

    SymbolReportMsg good = good_symbol();
    Message msg = notify(&good, sizeof(good));
    assert(symbol_handle_message(&msg) == 0);
    const SymbolDescriptor* d = symbol_descriptor(ss);
    assert(d && strcmp(d->name, "cognition_run") == 0);
    assert(strcmp(d->kind, "function") == 0);
    assert(strcmp(d->owner_module, "cognition") == 0);
    assert(d->exported == 1 && d->resolved == 0);

    /* Malformed payloads reject with state untouched. */
    SymbolReportMsg bad = good;
    msg = notify(&bad, sizeof(bad) - 1);
    assert(symbol_handle_message(&msg) == -1);
    msg = notify(&good, sizeof(good));
    msg.type = MSG_REQUEST;
    assert(symbol_handle_message(&msg) == -1);
    assert(symbol_handle_message(NULL) == -1);

    bad = good;
    memset(bad.name, 0, sizeof(bad.name));
    msg = notify(&bad, sizeof(bad));
    assert(symbol_handle_message(&msg) == -1);

    bad = good;
    bad.kind[sizeof(bad.kind) - 1] = 'x'; /* unterminated */
    msg = notify(&bad, sizeof(bad));
    assert(symbol_handle_message(&msg) == -1);

    bad = good;
    bad.owner_module[10] = 'x'; /* nonzero padding */
    msg = notify(&bad, sizeof(bad));
    assert(symbol_handle_message(&msg) == -1);

    bad = good;
    bad.exported = 2;
    msg = notify(&bad, sizeof(bad));
    assert(symbol_handle_message(&msg) == -1);

    bad = good;
    bad.resolved = -1;
    msg = notify(&bad, sizeof(bad));
    assert(symbol_handle_message(&msg) == -1);

    d = symbol_descriptor(ss);
    assert(d && strcmp(d->name, "cognition_run") == 0);
    assert(d->exported == 1 && d->resolved == 0);

    /* Explicit define resets flags; over-long text is a
     * no-op, never truncated into a collision. */
    symbol_define(ss, "helper", "function", "cognition");
    d = symbol_descriptor(ss);
    assert(d && strcmp(d->name, "helper") == 0);
    assert(d->exported == 0 && d->resolved == 0);

    char long_name[SYMBOL_NAME_MAX + 8];
    memset(long_name, 'a', sizeof(long_name) - 1);
    long_name[sizeof(long_name) - 1] = '\0';
    symbol_define(ss, long_name, "function", "cognition");
    symbol_define(ss, "", "function", "cognition");
    symbol_define(ss, "x", NULL, "cognition");
    d = symbol_descriptor(ss);
    assert(d && strcmp(d->name, "helper") == 0);

    /* Setters validate exactly; never coerced. */
    symbol_set_exported(ss, 1);
    symbol_set_resolved(ss, 2);
    d = symbol_descriptor(ss);
    assert(d->exported == 1 && d->resolved == 0);
    symbol_set_resolved(ss, 1);
    assert(symbol_descriptor(ss)->resolved == 1);

    /* Setters on an undefined symbol write nothing. */
    SymbolState fresh;
    symbol_init(&fresh);
    symbol_set_exported(&fresh, 1);
    symbol_set_resolved(&fresh, 1);
    assert(symbol_descriptor(&fresh) == NULL);
    symbol_init(NULL);
    symbol_run(NULL);
    symbol_cleanup(NULL);
    symbol_define(NULL, "x", "y", "z");
    symbol_set_exported(NULL, 1);
    assert(symbol_descriptor(NULL) == NULL);

    /* Ticking exports and resolves nothing. */
    for (int i = 0; i < 200; i++) symbol_run(ss);
    d = symbol_descriptor(ss);
    assert(d->exported == 1 && d->resolved == 1);
}

static void test_symbols(void) {
    symbols_init(symbols_module_state());
    SymbolsState* ss = symbols_module_state();
    assert(symbols_count(ss) == 0);
    assert(ss->unresolved_count == 0);

    SymbolReportMsg good = good_symbol();
    Message msg = notify(&good, sizeof(good));
    assert(symbols_handle_message(&msg) == 0);
    assert(symbols_count(ss) == 1);
    /* Exact on append, not only after a tick. */
    assert(ss->unresolved_count == 1);
    const SymbolDescriptor* d = symbols_find(ss, "cognition_run");
    assert(d && d->exported == 1 && d->resolved == 0);

    /* Duplicate name rejects instead of replacing. */
    SymbolReportMsg dup = good;
    dup.resolved = 1;
    msg = notify(&dup, sizeof(dup));
    assert(symbols_handle_message(&msg) == -1);
    assert(symbols_count(ss) == 1);
    assert(symbols_find(ss, "cognition_run")->resolved == 0);
    assert(ss->unresolved_count == 1);

    /* Malformed payloads reject with state untouched. */
    SymbolReportMsg bad = good;
    memset(bad.name, 0, sizeof(bad.name));
    strcpy(bad.name, "other");
    bad.exported = 7;
    msg = notify(&bad, sizeof(bad));
    assert(symbols_handle_message(&msg) == -1);
    assert(symbols_count(ss) == 1);
    assert(symbols_find(ss, "other") == NULL);

    /* Explicit add validates exactly. */
    SymbolDescriptor desc;
    memset(&desc, 0, sizeof(desc));
    strcpy(desc.name, "helper");
    strcpy(desc.kind, "function");
    strcpy(desc.owner_module, "cognition");
    desc.exported = 0;
    desc.resolved = 1;
    assert(symbols_add(ss, &desc) == 1);
    assert(ss->unresolved_count == 1);
    assert(symbols_add(ss, &desc) == -1); /* duplicate */
    desc.exported = 3;
    strcpy(desc.name, "bad_flag");
    assert(symbols_add(ss, &desc) == -1);
    memset(desc.name, 'b', sizeof(desc.name)); /* unterminated */
    desc.exported = 0;
    assert(symbols_add(ss, &desc) == -1);
    assert(symbols_add(NULL, &desc) == -1);
    assert(symbols_add(ss, NULL) == -1);
    assert(symbols_count(ss) == 2);

    /* set_resolved exact, count exact, never coerced. */
    assert(symbols_set_resolved(ss, "cognition_run", 1) == 0);
    assert(ss->unresolved_count == 0);
    assert(symbols_set_resolved(ss, "cognition_run", 1) == 0);
    assert(ss->unresolved_count == 0);
    assert(symbols_set_resolved(ss, "cognition_run", 2) == -1);
    assert(symbols_find(ss, "cognition_run")->resolved == 1);
    assert(symbols_set_resolved(ss, "missing", 1) == -1);
    assert(symbols_set_resolved(ss, "helper", 0) == 0);
    assert(ss->unresolved_count == 1);
    assert(symbols_find(ss, NULL) == NULL);
    assert(symbols_count(NULL) == 0);

    /* Full table rejects. */
    SymbolsState full;
    symbols_init(&full);
    for (int i = 0; i < SYMBOLS_MAX; i++) {
        SymbolDescriptor e;
        memset(&e, 0, sizeof(e));
        snprintf(e.name, sizeof(e.name), "sym_%d", i);
        strcpy(e.kind, "function");
        strcpy(e.owner_module, "cognition");
        e.resolved = 1;
        assert(symbols_add(&full, &e) == i);
    }
    SymbolDescriptor extra;
    memset(&extra, 0, sizeof(extra));
    strcpy(extra.name, "one_too_many");
    strcpy(extra.kind, "function");
    strcpy(extra.owner_module, "cognition");
    assert(symbols_add(&full, &extra) == -1);
    assert(symbols_count(&full) == SYMBOLS_MAX);
    assert(full.unresolved_count == 0);

    for (int i = 0; i < 200; i++) symbols_run(ss);
    assert(symbols_count(ss) == 2);
    assert(ss->unresolved_count == 1);
    symbols_init(NULL);
    symbols_run(NULL);
    symbols_cleanup(NULL);
}

static void test_type(void) {
    type_init(type_module_state());
    TypeState* ts = type_module_state();
    assert(type_descriptor(ts) == NULL);
    assert(sizeof(TypeReportMsg) <= MAX_MESSAGE_SIZE);

    TypeReportMsg good = good_type();
    Message msg = notify(&good, sizeof(good));
    assert(type_handle_message(&msg) == 0);
    const TypeDescriptor* d = type_descriptor(ts);
    assert(d && strcmp(d->name, "Message") == 0);
    assert(strcmp(d->kind, "struct") == 0);
    assert(d->size_bytes == 272);
    assert(d->pointer_depth == 1 && d->is_const == 1);

    /* A void/incomplete type records size 0 exactly. */
    TypeReportMsg void_type = good;
    memset(void_type.name, 0, sizeof(void_type.name));
    strcpy(void_type.name, "void");
    memset(void_type.kind, 0, sizeof(void_type.kind));
    strcpy(void_type.kind, "void");
    void_type.size_bytes = 0;
    void_type.pointer_depth = 0;
    void_type.is_const = 0;
    msg = notify(&void_type, sizeof(void_type));
    assert(type_handle_message(&msg) == 0);
    d = type_descriptor(ts);
    assert(d->size_bytes == 0 && d->pointer_depth == 0);

    msg = notify(&good, sizeof(good));
    assert(type_handle_message(&msg) == 0);

    /* Malformed payloads reject with state untouched. */
    TypeReportMsg bad = good;
    msg = notify(&bad, sizeof(bad) - 1);
    assert(type_handle_message(&msg) == -1);
    msg = notify(&good, sizeof(good));
    msg.type = MSG_REQUEST;
    assert(type_handle_message(&msg) == -1);
    assert(type_handle_message(NULL) == -1);

    bad = good;
    memset(bad.kind, 0, sizeof(bad.kind));
    msg = notify(&bad, sizeof(bad));
    assert(type_handle_message(&msg) == -1);

    bad = good;
    bad.name[sizeof(bad.name) - 1] = 'x';
    msg = notify(&bad, sizeof(bad));
    assert(type_handle_message(&msg) == -1);

    bad = good;
    bad.pointer_depth = -1;
    msg = notify(&bad, sizeof(bad));
    assert(type_handle_message(&msg) == -1);

    bad = good;
    bad.is_const = 2;
    msg = notify(&bad, sizeof(bad));
    assert(type_handle_message(&msg) == -1);

    d = type_descriptor(ts);
    assert(d && strcmp(d->name, "Message") == 0);
    assert(d->pointer_depth == 1 && d->is_const == 1);

    /* Explicit define resets depth/constness; over-long
     * text is a no-op. */
    type_define(ts, "int", "scalar", 4);
    d = type_descriptor(ts);
    assert(d && d->size_bytes == 4);
    assert(d->pointer_depth == 0 && d->is_const == 0);

    char long_kind[TYPE_KIND_MAX + 8];
    memset(long_kind, 'k', sizeof(long_kind) - 1);
    long_kind[sizeof(long_kind) - 1] = '\0';
    type_define(ts, "int", long_kind, 4);
    type_define(ts, "", "scalar", 4);
    d = type_descriptor(ts);
    assert(d && strcmp(d->kind, "scalar") == 0);

    type_set_pointer_depth(ts, 2);
    type_set_pointer_depth(ts, -1);
    type_set_const(ts, 1);
    type_set_const(ts, 5);
    d = type_descriptor(ts);
    assert(d->pointer_depth == 2 && d->is_const == 1);

    TypeState fresh;
    type_init(&fresh);
    type_set_pointer_depth(&fresh, 1);
    type_set_const(&fresh, 1);
    assert(type_descriptor(&fresh) == NULL);
    type_init(NULL);
    type_run(NULL);
    type_cleanup(NULL);
    type_define(NULL, "x", "y", 1);
    assert(type_descriptor(NULL) == NULL);

    for (int i = 0; i < 200; i++) type_run(ts);
    d = type_descriptor(ts);
    assert(d->size_bytes == 4 && d->pointer_depth == 2);
}

static void test_types(void) {
    types_init(types_module_state());
    TypesState* ts = types_module_state();
    assert(types_count(ts) == 0);
    assert(ts->pointer_type_count == 0);

    TypeReportMsg good = good_type();
    Message msg = notify(&good, sizeof(good));
    assert(types_handle_message(&msg) == 0);
    assert(types_count(ts) == 1);
    assert(ts->pointer_type_count == 1);
    const TypeDescriptor* d = types_find(ts, "Message");
    assert(d && d->size_bytes == 272 && d->is_const == 1);

    /* Duplicate name rejects instead of replacing. */
    TypeReportMsg dup = good;
    dup.pointer_depth = 0;
    msg = notify(&dup, sizeof(dup));
    assert(types_handle_message(&msg) == -1);
    assert(types_count(ts) == 1);
    assert(types_find(ts, "Message")->pointer_depth == 1);
    assert(ts->pointer_type_count == 1);

    TypeReportMsg bad = good;
    memset(bad.name, 0, sizeof(bad.name));
    strcpy(bad.name, "other");
    bad.pointer_depth = -2;
    msg = notify(&bad, sizeof(bad));
    assert(types_handle_message(&msg) == -1);
    assert(types_count(ts) == 1);

    TypeDescriptor desc;
    memset(&desc, 0, sizeof(desc));
    strcpy(desc.name, "int");
    strcpy(desc.kind, "scalar");
    desc.size_bytes = 4;
    assert(types_add(ts, &desc) == 1);
    assert(ts->pointer_type_count == 1);
    assert(types_add(ts, &desc) == -1);
    desc.is_const = 9;
    strcpy(desc.name, "bad_flag");
    assert(types_add(ts, &desc) == -1);
    assert(types_add(NULL, &desc) == -1);
    assert(types_add(ts, NULL) == -1);
    assert(types_count(ts) == 2);
    assert(types_find(ts, NULL) == NULL);
    assert(types_count(NULL) == 0);

    TypesState full;
    types_init(&full);
    for (int i = 0; i < TYPES_MAX; i++) {
        TypeDescriptor e;
        memset(&e, 0, sizeof(e));
        snprintf(e.name, sizeof(e.name), "type_%d", i);
        strcpy(e.kind, "scalar");
        e.size_bytes = 1;
        assert(types_add(&full, &e) == i);
    }
    TypeDescriptor extra;
    memset(&extra, 0, sizeof(extra));
    strcpy(extra.name, "one_too_many");
    strcpy(extra.kind, "scalar");
    assert(types_add(&full, &extra) == -1);
    assert(types_count(&full) == TYPES_MAX);
    assert(full.pointer_type_count == 0);

    for (int i = 0; i < 200; i++) types_run(ts);
    assert(types_count(ts) == 2);
    assert(ts->pointer_type_count == 1);
    types_init(NULL);
    types_run(NULL);
    types_cleanup(NULL);
}

static void test_field(void) {
    field_init(field_module_state());
    FieldState* fs = field_module_state();
    assert(field_descriptor(fs) == NULL);
    assert(sizeof(FieldReportMsg) <= MAX_MESSAGE_SIZE);

    FieldReportMsg good = good_field();
    Message msg = notify(&good, sizeof(good));
    assert(field_handle_message(&msg) == 0);
    const FieldDescriptor* d = field_descriptor(fs);
    assert(d && strcmp(d->name, "size") == 0);
    assert(strcmp(d->type_name, "size_t") == 0);
    assert(d->offset_bytes == 256 && d->size_bytes == 8);
    assert(d->mutable_flag == 1);

    /* Malformed payloads reject with state untouched. */
    FieldReportMsg bad = good;
    msg = notify(&bad, sizeof(bad) - 1);
    assert(field_handle_message(&msg) == -1);
    msg = notify(&good, sizeof(good));
    msg.type = MSG_REQUEST;
    assert(field_handle_message(&msg) == -1);
    assert(field_handle_message(NULL) == -1);

    bad = good;
    memset(bad.type_name, 0, sizeof(bad.type_name));
    msg = notify(&bad, sizeof(bad));
    assert(field_handle_message(&msg) == -1);

    bad = good;
    bad.name[sizeof(bad.name) - 1] = 'x';
    msg = notify(&bad, sizeof(bad));
    assert(field_handle_message(&msg) == -1);

    bad = good;
    bad.size_bytes = 0;
    msg = notify(&bad, sizeof(bad));
    assert(field_handle_message(&msg) == -1);

    bad = good;
    bad.mutable_flag = -1;
    msg = notify(&bad, sizeof(bad));
    assert(field_handle_message(&msg) == -1);

    d = field_descriptor(fs);
    assert(d && d->offset_bytes == 256 && d->mutable_flag == 1);

    /* Explicit define resets mutable; zero size and
     * over-long text are no-ops. */
    field_define(fs, "type", "int", 0, 4);
    d = field_descriptor(fs);
    assert(d && d->size_bytes == 4 && d->mutable_flag == 0);
    field_define(fs, "type", "int", 0, 0);
    char long_name[FIELD_NAME_MAX + 8];
    memset(long_name, 'f', sizeof(long_name) - 1);
    long_name[sizeof(long_name) - 1] = '\0';
    field_define(fs, long_name, "int", 0, 4);
    d = field_descriptor(fs);
    assert(d && strcmp(d->name, "type") == 0 && d->size_bytes == 4);

    field_set_mutable(fs, 1);
    field_set_mutable(fs, 3);
    assert(field_descriptor(fs)->mutable_flag == 1);

    FieldState fresh;
    field_init(&fresh);
    field_set_mutable(&fresh, 1);
    assert(field_descriptor(&fresh) == NULL);
    field_init(NULL);
    field_run(NULL);
    field_cleanup(NULL);
    field_define(NULL, "x", "y", 0, 1);
    assert(field_descriptor(NULL) == NULL);

    for (int i = 0; i < 200; i++) field_run(fs);
    d = field_descriptor(fs);
    assert(d->offset_bytes == 0 && d->mutable_flag == 1);
}

static void test_fields(void) {
    fields_init(fields_module_state());
    FieldsState* fs = fields_module_state();
    assert(fields_count(fs) == 0);
    assert(fs->total_size_bytes == 0);

    FieldReportMsg good = good_field();
    Message msg = notify(&good, sizeof(good));
    assert(fields_handle_message(&msg) == 0);
    assert(fields_count(fs) == 1);
    /* Exact on append, not only after a tick. */
    assert(fs->total_size_bytes == 8);
    const FieldDescriptor* d = fields_find(fs, "size");
    assert(d && d->offset_bytes == 256 && d->mutable_flag == 1);

    /* Duplicate name rejects instead of replacing. */
    FieldReportMsg dup = good;
    dup.size_bytes = 16;
    msg = notify(&dup, sizeof(dup));
    assert(fields_handle_message(&msg) == -1);
    assert(fields_count(fs) == 1);
    assert(fs->total_size_bytes == 8);

    FieldReportMsg bad = good;
    memset(bad.name, 0, sizeof(bad.name));
    strcpy(bad.name, "other");
    bad.size_bytes = 0;
    msg = notify(&bad, sizeof(bad));
    assert(fields_handle_message(&msg) == -1);
    assert(fields_count(fs) == 1);

    FieldDescriptor desc;
    memset(&desc, 0, sizeof(desc));
    strcpy(desc.name, "type");
    strcpy(desc.type_name, "int");
    desc.offset_bytes = 0;
    desc.size_bytes = 4;
    assert(fields_add(fs, &desc) == 1);
    assert(fs->total_size_bytes == 12);
    assert(fields_add(fs, &desc) == -1);
    desc.mutable_flag = 4;
    strcpy(desc.name, "bad_flag");
    assert(fields_add(fs, &desc) == -1);
    assert(fields_add(NULL, &desc) == -1);
    assert(fields_add(fs, NULL) == -1);
    assert(fields_count(fs) == 2);
    assert(fields_find(fs, NULL) == NULL);
    assert(fields_count(NULL) == 0);

    /* A total that would overflow rejects, never wraps. */
    FieldsState big;
    fields_init(&big);
    FieldDescriptor huge;
    memset(&huge, 0, sizeof(huge));
    strcpy(huge.name, "huge");
    strcpy(huge.type_name, "char");
    huge.size_bytes = SIZE_MAX;
    assert(fields_add(&big, &huge) == 0);
    assert(big.total_size_bytes == SIZE_MAX);
    FieldDescriptor one;
    memset(&one, 0, sizeof(one));
    strcpy(one.name, "one");
    strcpy(one.type_name, "char");
    one.size_bytes = 1;
    assert(fields_add(&big, &one) == -1);
    assert(fields_count(&big) == 1);
    assert(big.total_size_bytes == SIZE_MAX);

    FieldsState full;
    fields_init(&full);
    for (int i = 0; i < FIELDS_MAX; i++) {
        FieldDescriptor e;
        memset(&e, 0, sizeof(e));
        snprintf(e.name, sizeof(e.name), "field_%d", i);
        strcpy(e.type_name, "char");
        e.offset_bytes = (size_t)i;
        e.size_bytes = 1;
        assert(fields_add(&full, &e) == i);
    }
    FieldDescriptor extra;
    memset(&extra, 0, sizeof(extra));
    strcpy(extra.name, "one_too_many");
    strcpy(extra.type_name, "char");
    extra.size_bytes = 1;
    assert(fields_add(&full, &extra) == -1);
    assert(fields_count(&full) == FIELDS_MAX);
    assert(full.total_size_bytes == FIELDS_MAX);

    for (int i = 0; i < 200; i++) fields_run(fs);
    assert(fields_count(fs) == 2);
    assert(fs->total_size_bytes == 12);
    fields_init(NULL);
    fields_run(NULL);
    fields_cleanup(NULL);
}

int main(void) {
    test_symbol();
    test_symbols();
    test_type();
    test_types();
    test_field();
    test_fields();
    printf("type handler tests passed\n");
    return 0;
}
