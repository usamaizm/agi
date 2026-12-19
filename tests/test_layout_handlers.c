/* Dummy-handler tranche 27: layout-cluster handler
 * contracts. Accept records exactly; unknown types and
 * malformed payloads reject (-1) with state untouched;
 * nothing fabricates a prediction, fatal call,
 * alignment, saving, offset, or cleanup, and nothing is
 * predicted, aborted, aligned, packed, laid out,
 * entered, or exited by message. */
#include "branch.h"
#include "noreturn.h"
#include "alignment.h"
#include "pack.h"
#include "offset.h"
#include "scope.h"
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

static BranchReportMsg good_branch(void) {
    BranchReportMsg m;
    memset(&m, 0, sizeof(m));
    m.taken_count = 3;
    m.not_taken_count = 1;
    m.last_hint = 1;
    return m;
}

static NoreturnReportMsg good_noreturn(void) {
    NoreturnReportMsg m;
    memset(&m, 0, sizeof(m));
    strcpy(m.last_reason, "invariant broken");
    m.called_count = 2;
    return m;
}

static AlignmentReportMsg good_alignment(void) {
    AlignmentReportMsg m;
    memset(&m, 0, sizeof(m));
    m.alignment_count = 3;
    m.last_alignment = 16;
    m.max_alignment = 64;
    return m;
}

static PackReportMsg good_pack(void) {
    PackReportMsg m;
    memset(&m, 0, sizeof(m));
    m.pack_count = 2;
    m.bytes_saved = 5;
    m.last_size = 7;
    return m;
}

static OffsetReportMsg good_offset(void) {
    OffsetReportMsg m;
    memset(&m, 0, sizeof(m));
    m.offset_count = 3;
    m.last_offset = 16;
    m.last_struct_size = 24;
    return m;
}

static ScopeReportMsg good_scope(void) {
    ScopeReportMsg m;
    memset(&m, 0, sizeof(m));
    m.cleanup_count = 2;
    m.last_scope_id = 3;
    m.error_count = 1;
    return m;
}

static void test_branch(void) {
    BranchState* bs = branch_module_state();
    branch_init(bs);
    assert(bs->prediction_accuracy == -1.0f);
    assert(bs->last_hint == -1);
    assert(branch_accuracy(bs) == -1.0f);
    assert(branch_accuracy(NULL) == -1.0f);
    branch_taken(NULL);
    branch_not_taken(NULL);

    /* Explicit outcomes: accuracy is the taken fraction,
     * exact after either outcome (it used to flip
     * meaning with the last outcome). */
    branch_taken(bs);
    branch_taken(bs);
    branch_not_taken(bs);
    assert(bs->taken_count == 2 && bs->not_taken_count == 1);
    assert(bs->last_hint == 0);
    assert(fabsf(branch_accuracy(bs) - 2.0f / 3.0f) < 1e-6f);
    assert(bs->prediction_accuracy == branch_accuracy(bs));

    BranchReportMsg good = good_branch();
    Message msg = notify(&good, sizeof(good));
    assert(branch_handle_message(&msg) == 0);
    assert(bs->taken_count == 3 && bs->not_taken_count == 1);
    assert(bs->last_hint == 1);
    assert(bs->prediction_accuracy == 0.75f);

    /* Empty report records nothing reported. */
    BranchReportMsg empty;
    memset(&empty, 0, sizeof(empty));
    empty.last_hint = -1;
    msg = notify(&empty, sizeof(empty));
    assert(branch_handle_message(&msg) == 0);
    assert(bs->taken_count == 0 && bs->last_hint == -1);
    assert(bs->prediction_accuracy == -1.0f);

    msg = notify(&good, sizeof(good));
    assert(branch_handle_message(&msg) == 0);

    BranchReportMsg bad = good;
    bad.taken_count = -1;
    msg = notify(&bad, sizeof(bad));
    assert(branch_handle_message(&msg) == -1);
    bad = good; bad.last_hint = 2;
    msg = notify(&bad, sizeof(bad));
    assert(branch_handle_message(&msg) == -1);
    bad = good; bad.taken_count = 0; /* last taken, none taken */
    msg = notify(&bad, sizeof(bad));
    assert(branch_handle_message(&msg) == -1);
    bad = good; bad.last_hint = -1; /* outcomes, no last */
    msg = notify(&bad, sizeof(bad));
    assert(branch_handle_message(&msg) == -1);
    bad = good; bad.not_taken_count = 0; bad.last_hint = 0;
    msg = notify(&bad, sizeof(bad));
    assert(branch_handle_message(&msg) == -1);
    assert(bs->taken_count == 3 && bs->not_taken_count == 1);

    msg = notify(&good, sizeof(good));
    msg.type = MSG_REQUEST;
    assert(branch_handle_message(&msg) == -1);
    msg = notify(&good, sizeof(good) - 1);
    assert(branch_handle_message(&msg) == -1);
    assert(branch_handle_message(NULL) == -1);
    assert(bs->taken_count == 3);

    /* Overflow never wraps a count. */
    bs->taken_count = INT_MAX;
    branch_taken(bs);
    assert(bs->taken_count == INT_MAX);

    for (int i = 0; i < 200; i++) branch_run(bs);
    assert(bs->taken_count == INT_MAX);
    branch_init(NULL);
    branch_cleanup(NULL);
}

static void test_noreturn(void) {
    NoreturnState* ns = noreturn_module_state();
    noreturn_init(ns);
    assert(ns->called_count == 0 && ns->last_reason[0] == '\0');

    NoreturnReportMsg good = good_noreturn();
    Message msg = notify(&good, sizeof(good));
    /* Recording a fatal call aborts nothing. */
    assert(noreturn_handle_message(&msg) == 0);
    assert(ns->called_count == 2);
    assert(strcmp(ns->last_reason, "invariant broken") == 0);

    NoreturnReportMsg empty;
    memset(&empty, 0, sizeof(empty));
    msg = notify(&empty, sizeof(empty));
    assert(noreturn_handle_message(&msg) == 0);
    assert(ns->called_count == 0 && ns->last_reason[0] == '\0');

    msg = notify(&good, sizeof(good));
    assert(noreturn_handle_message(&msg) == 0);

    NoreturnReportMsg bad = good;
    bad.called_count = -1;
    msg = notify(&bad, sizeof(bad));
    assert(noreturn_handle_message(&msg) == -1);
    bad = good; bad.called_count = 0; /* reason, no call */
    msg = notify(&bad, sizeof(bad));
    assert(noreturn_handle_message(&msg) == -1);
    bad = good; memset(bad.last_reason, 0, sizeof(bad.last_reason));
    msg = notify(&bad, sizeof(bad)); /* call, no reason */
    assert(noreturn_handle_message(&msg) == -1);
    bad = good; bad.last_reason[20] = 'x'; /* not zero-padded */
    msg = notify(&bad, sizeof(bad));
    assert(noreturn_handle_message(&msg) == -1);
    bad = good; memset(bad.last_reason, 'a', sizeof(bad.last_reason));
    msg = notify(&bad, sizeof(bad)); /* unterminated */
    assert(noreturn_handle_message(&msg) == -1);
    assert(ns->called_count == 2);
    assert(strcmp(ns->last_reason, "invariant broken") == 0);

    msg = notify(&good, sizeof(good));
    msg.type = MSG_REQUEST;
    assert(noreturn_handle_message(&msg) == -1);
    msg = notify(&good, sizeof(good) - 1);
    assert(noreturn_handle_message(&msg) == -1);
    assert(noreturn_handle_message(NULL) == -1);

    for (int i = 0; i < 200; i++) noreturn_run(ns);
    assert(ns->called_count == 2);
    noreturn_init(NULL);
    noreturn_cleanup(NULL);
}

static void test_alignment(void) {
    AlignmentState* as = alignment_module_state();
    alignment_init(as);
    assert(alignment_get(as) == 0);
    assert(alignment_get(NULL) == 0);
    alignment_set(NULL, 16);

    alignment_set(as, 16);
    alignment_set(as, 64);
    alignment_set(as, 8);
    assert(as->alignment_count == 3);
    assert(as->last_alignment == 8);
    assert(as->max_alignment == 64);
    /* Not a power of two: records nothing. */
    alignment_set(as, 24);
    alignment_set(as, 0);
    alignment_set(as, -16);
    assert(as->alignment_count == 3 && as->last_alignment == 8);

    AlignmentReportMsg good = good_alignment();
    Message msg = notify(&good, sizeof(good));
    assert(alignment_handle_message(&msg) == 0);
    assert(as->alignment_count == 3);
    assert(as->last_alignment == 16 && as->max_alignment == 64);

    AlignmentReportMsg empty;
    memset(&empty, 0, sizeof(empty));
    msg = notify(&empty, sizeof(empty));
    assert(alignment_handle_message(&msg) == 0);
    assert(as->alignment_count == 0 && as->last_alignment == 0);

    msg = notify(&good, sizeof(good));
    assert(alignment_handle_message(&msg) == 0);

    AlignmentReportMsg bad = good;
    bad.alignment_count = -1;
    msg = notify(&bad, sizeof(bad));
    assert(alignment_handle_message(&msg) == -1);
    bad = good; bad.last_alignment = 24;
    msg = notify(&bad, sizeof(bad));
    assert(alignment_handle_message(&msg) == -1);
    bad = good; bad.max_alignment = 8; /* max below last */
    msg = notify(&bad, sizeof(bad));
    assert(alignment_handle_message(&msg) == -1);
    bad = good; bad.alignment_count = 0; /* values, no records */
    msg = notify(&bad, sizeof(bad));
    assert(alignment_handle_message(&msg) == -1);
    bad = good; bad.last_alignment = 0;
    msg = notify(&bad, sizeof(bad));
    assert(alignment_handle_message(&msg) == -1);
    assert(as->alignment_count == 3 && as->last_alignment == 16);

    msg = notify(&good, sizeof(good));
    msg.type = MSG_REQUEST;
    assert(alignment_handle_message(&msg) == -1);
    msg = notify(&good, sizeof(good) - 1);
    assert(alignment_handle_message(&msg) == -1);
    assert(alignment_handle_message(NULL) == -1);

    as->alignment_count = INT_MAX;
    alignment_set(as, 32);
    assert(as->alignment_count == INT_MAX);
    assert(as->last_alignment == 16);

    for (int i = 0; i < 200; i++) alignment_run(as);
    assert(as->alignment_count == INT_MAX);
    alignment_init(NULL);
    alignment_cleanup(NULL);
}

static void test_pack(void) {
    PackState* ps = pack_module_state();
    pack_init(ps);
    assert(pack_get_savings(ps) == -1.0f);
    assert(pack_get_savings(NULL) == -1.0f);

    assert(pack_sizeof(ps, "PackedData", 12, 7) == 7);
    assert(ps->pack_count == 1 && ps->bytes_saved == 5);
    assert(ps->last_size == 7);
    assert(pack_sizeof(ps, "Same", 8, 8) == 8);
    assert(ps->pack_count == 2 && ps->bytes_saved == 5);
    assert(pack_get_savings(ps) == 2.5f);
    /* Packed larger than normal claims no saving. */
    assert(pack_sizeof(ps, "Bad", 7, 12) == 0);
    assert(pack_sizeof(ps, NULL, 12, 7) == 0);
    assert(pack_sizeof(ps, "", 12, 7) == 0);
    assert(pack_sizeof(ps, "Zero", 0, 0) == 0);
    assert(pack_sizeof(NULL, "X", 12, 7) == 0);
    assert(ps->pack_count == 2 && ps->bytes_saved == 5);

    PackReportMsg good = good_pack();
    Message msg = notify(&good, sizeof(good));
    assert(pack_handle_message(&msg) == 0);
    assert(ps->pack_count == 2 && ps->bytes_saved == 5);
    assert(ps->last_size == 7);

    PackReportMsg empty;
    memset(&empty, 0, sizeof(empty));
    msg = notify(&empty, sizeof(empty));
    assert(pack_handle_message(&msg) == 0);
    assert(ps->pack_count == 0 && ps->bytes_saved == 0);
    assert(pack_get_savings(ps) == -1.0f);

    msg = notify(&good, sizeof(good));
    assert(pack_handle_message(&msg) == 0);

    PackReportMsg bad = good;
    bad.pack_count = -1;
    msg = notify(&bad, sizeof(bad));
    assert(pack_handle_message(&msg) == -1);
    bad = good; bad.last_size = 0;
    msg = notify(&bad, sizeof(bad));
    assert(pack_handle_message(&msg) == -1);
    bad = good; bad.pack_count = 0; /* totals, no records */
    msg = notify(&bad, sizeof(bad));
    assert(pack_handle_message(&msg) == -1);
    assert(ps->pack_count == 2 && ps->bytes_saved == 5);

    msg = notify(&good, sizeof(good));
    msg.type = MSG_REQUEST;
    assert(pack_handle_message(&msg) == -1);
    msg = notify(&good, sizeof(good) - 1);
    assert(pack_handle_message(&msg) == -1);
    assert(pack_handle_message(NULL) == -1);

    /* Ticking packs and counts no demo. */
    for (int i = 0; i < 200; i++) pack_run(ps);
    assert(ps->pack_count == 2 && ps->bytes_saved == 5);
    pack_init(NULL);
    pack_cleanup(NULL);
}

static void test_offset(void) {
    OffsetState* os = offset_module_state();
    offset_init(os);
    assert(offset_get(os) == 0);
    assert(offset_get(NULL) == (size_t)-1);
    assert(offset_container_of_demo(os) == 0);
    assert(offset_container_of_demo(NULL) == -1);
    assert(os->offset_count == 0);

    assert(offset_calc(os, 0, "x") == 0);
    assert(offset_calc(os, 8, "y") == 8);
    assert(os->offset_count == 2 && os->last_offset == 8);
    assert(offset_calc(os, 16, NULL) == (size_t)-1);
    assert(offset_calc(os, 16, "") == (size_t)-1);
    assert(offset_calc(NULL, 16, "z") == (size_t)-1);
    assert(os->offset_count == 2 && os->last_offset == 8);

    OffsetReportMsg good = good_offset();
    Message msg = notify(&good, sizeof(good));
    assert(offset_handle_message(&msg) == 0);
    assert(os->offset_count == 3 && os->last_offset == 16);
    assert(os->last_struct_size == 24);
    /* Outside the reported struct size rejects. */
    assert(offset_calc(os, 24, "past") == (size_t)-1);
    assert(os->offset_count == 3 && os->last_offset == 16);
    assert(offset_calc(os, 20, "inside") == 20);

    OffsetReportMsg empty;
    memset(&empty, 0, sizeof(empty));
    msg = notify(&empty, sizeof(empty));
    assert(offset_handle_message(&msg) == 0);
    assert(os->offset_count == 0 && os->last_struct_size == 0);

    /* Struct size unreported is allowed. */
    OffsetReportMsg partial = good;
    partial.last_struct_size = 0;
    msg = notify(&partial, sizeof(partial));
    assert(offset_handle_message(&msg) == 0);
    assert(os->last_offset == 16 && os->last_struct_size == 0);

    msg = notify(&good, sizeof(good));
    assert(offset_handle_message(&msg) == 0);

    OffsetReportMsg bad = good;
    bad.offset_count = -1;
    msg = notify(&bad, sizeof(bad));
    assert(offset_handle_message(&msg) == -1);
    bad = good; bad.last_offset = 24; /* outside struct */
    msg = notify(&bad, sizeof(bad));
    assert(offset_handle_message(&msg) == -1);
    bad = good; bad.offset_count = 0; /* totals, no records */
    msg = notify(&bad, sizeof(bad));
    assert(offset_handle_message(&msg) == -1);
    assert(os->offset_count == 3 && os->last_offset == 16);

    msg = notify(&good, sizeof(good));
    msg.type = MSG_REQUEST;
    assert(offset_handle_message(&msg) == -1);
    msg = notify(&good, sizeof(good) - 1);
    assert(offset_handle_message(&msg) == -1);
    assert(offset_handle_message(NULL) == -1);

    /* Ticking computes and counts no demo layout. */
    for (int i = 0; i < 200; i++) offset_run(os);
    assert(os->offset_count == 3 && os->last_offset == 16);
    offset_init(NULL);
    offset_cleanup(NULL);
}

static void test_scope(void) {
    ScopeState* ss = scope_module_state();
    scope_init(ss);
    assert(scope_get_count(ss) == 0);
    assert(scope_get_count(NULL) == -1);
    assert(scope_enter(NULL) == -1);
    scope_exit(NULL);

    /* Exit with none open records an error, no cleanup. */
    scope_exit(ss);
    assert(ss->cleanup_count == 0 && ss->error_count == 1);

    assert(scope_enter(ss) == 1);
    assert(scope_enter(ss) == 2);
    scope_exit(ss);
    assert(ss->cleanup_count == 1 && ss->last_scope_id == 2);
    scope_exit(ss);
    scope_exit(ss); /* none open again */
    assert(ss->cleanup_count == 2 && ss->error_count == 2);

    ScopeReportMsg good = good_scope();
    Message msg = notify(&good, sizeof(good));
    assert(scope_handle_message(&msg) == 0);
    assert(ss->cleanup_count == 2 && ss->last_scope_id == 3);
    assert(ss->error_count == 1);

    ScopeReportMsg empty;
    memset(&empty, 0, sizeof(empty));
    msg = notify(&empty, sizeof(empty));
    assert(scope_handle_message(&msg) == 0);
    assert(ss->cleanup_count == 0 && ss->last_scope_id == 0);

    msg = notify(&good, sizeof(good));
    assert(scope_handle_message(&msg) == 0);

    ScopeReportMsg bad = good;
    bad.cleanup_count = 4; /* more cleanups than scopes */
    msg = notify(&bad, sizeof(bad));
    assert(scope_handle_message(&msg) == -1);
    bad = good; bad.error_count = -1;
    msg = notify(&bad, sizeof(bad));
    assert(scope_handle_message(&msg) == -1);
    bad = good; bad.last_scope_id = -1;
    msg = notify(&bad, sizeof(bad));
    assert(scope_handle_message(&msg) == -1);
    assert(ss->cleanup_count == 2 && ss->last_scope_id == 3);

    msg = notify(&good, sizeof(good));
    msg.type = MSG_REQUEST;
    assert(scope_handle_message(&msg) == -1);
    msg = notify(&good, sizeof(good) - 1);
    assert(scope_handle_message(&msg) == -1);
    assert(scope_handle_message(NULL) == -1);

    ss->last_scope_id = INT_MAX;
    ss->cleanup_count = INT_MAX;
    assert(scope_enter(ss) == -1);
    assert(ss->last_scope_id == INT_MAX);

    /* Ticking enters and exits no demo scope. */
    for (int i = 0; i < 200; i++) scope_run(ss);
    assert(ss->last_scope_id == INT_MAX);
    assert(ss->cleanup_count == INT_MAX);
    scope_init(NULL);
    scope_cleanup(NULL);
}

int main(void) {
    test_branch();
    test_noreturn();
    test_alignment();
    test_pack();
    test_offset();
    test_scope();
    printf("test_layout_handlers: all passed\n");
    return 0;
}
