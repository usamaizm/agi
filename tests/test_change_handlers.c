/* Dummy-handler tranche 24: change-cluster handler
 * contracts. Accept records exactly; unknown types and
 * malformed payloads reject (-1) with state untouched;
 * nothing fabricates application, resolution, activity,
 * logging, or a count, and nothing is applied, resolved,
 * started, or ended by message. */
#include "patch.h"
#include "patches.h"
#include "review.h"
#include "reviews.h"
#include "track.h"
#include "tracking.h"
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

static PatchReportMsg good_patch(void) {
    PatchReportMsg m;
    memset(&m, 0, sizeof(m));
    m.id = 7;
    strcpy(m.target_file, "harness.c");
    strcpy(m.summary, "install change handlers");
    m.line_start = 10;
    m.line_end = 20;
    m.applied = 1;
    return m;
}

static ReviewReportMsg good_review(void) {
    ReviewReportMsg m;
    memset(&m, 0, sizeof(m));
    m.id = 3;
    strcpy(m.target, "patch.c");
    strcpy(m.finding, "truncates target");
    m.severity = 2;
    m.resolved = 0;
    return m;
}

static TrackReportMsg good_track(void) {
    TrackReportMsg m;
    memset(&m, 0, sizeof(m));
    strcpy(m.label, "handlers_live");
    m.value = 150;
    m.timestamp = 1700000000;
    m.is_active = 1;
    return m;
}

static TrackingReportMsg good_tracking(void) {
    TrackingReportMsg m;
    memset(&m, 0, sizeof(m));
    m.session_id = 5;
    strcpy(m.description, "tranche 24");
    m.item_count = 6;
    m.started_at = 1700000000;
    m.ended_at = 0;
    m.is_active = 1;
    m.is_logging = 1;
    return m;
}

static void test_patch(void) {
    patch_init(patch_module_state());
    PatchState* ps = patch_module_state();
    assert(patch_descriptor(ps) == NULL);
    assert(sizeof(PatchReportMsg) <= MAX_MESSAGE_SIZE);

    PatchReportMsg good = good_patch();
    Message msg = notify(&good, sizeof(good));
    assert(patch_handle_message(&msg) == 0);
    const PatchDescriptor* d = patch_descriptor(ps);
    assert(d && d->id == 7);
    assert(strcmp(d->target_file, "harness.c") == 0);
    assert(strcmp(d->summary, "install change handlers") == 0);
    assert(d->line_start == 10 && d->line_end == 20);
    assert(d->applied == 1);

    /* Empty summary and 0/0 lines are unreported. */
    PatchReportMsg bare = good;
    memset(bare.summary, 0, sizeof(bare.summary));
    bare.line_start = 0;
    bare.line_end = 0;
    bare.applied = 0;
    msg = notify(&bare, sizeof(bare));
    assert(patch_handle_message(&msg) == 0);
    d = patch_descriptor(ps);
    assert(d->summary[0] == '\0' && d->line_start == 0);
    assert(d->applied == 0);

    /* Malformed payloads reject, state untouched. */
    PatchReportMsg bad = good;
    bad.id = 0;
    msg = notify(&bad, sizeof(bad));
    assert(patch_handle_message(&msg) == -1);
    bad = good;
    memset(bad.target_file, 0, sizeof(bad.target_file));
    msg = notify(&bad, sizeof(bad));
    assert(patch_handle_message(&msg) == -1);
    bad = good;
    bad.target_file[sizeof(bad.target_file) - 1] = 'x';
    msg = notify(&bad, sizeof(bad));
    assert(patch_handle_message(&msg) == -1);
    bad = good;
    bad.summary[40] = 'x'; /* nonzero padding */
    msg = notify(&bad, sizeof(bad));
    assert(patch_handle_message(&msg) == -1);
    bad = good;
    bad.line_start = 21; /* end before start */
    msg = notify(&bad, sizeof(bad));
    assert(patch_handle_message(&msg) == -1);
    bad = good;
    bad.line_start = 0; /* half-reported range */
    msg = notify(&bad, sizeof(bad));
    assert(patch_handle_message(&msg) == -1);
    bad = good;
    bad.applied = 2;
    msg = notify(&bad, sizeof(bad));
    assert(patch_handle_message(&msg) == -1);
    msg = notify(&good, sizeof(good) - 1);
    assert(patch_handle_message(&msg) == -1);
    msg = notify(&good, sizeof(good));
    msg.type = MSG_REQUEST;
    assert(patch_handle_message(&msg) == -1);
    assert(patch_handle_message(NULL) == -1);
    d = patch_descriptor(ps);
    assert(d->id == 7 && d->applied == 0);

    /* Explicit define resets stale lines/applied and
     * rejects over-long text instead of truncating. */
    patch_define(ps, 8, "review.c", "");
    d = patch_descriptor(ps);
    assert(d->id == 8 && d->line_start == 0 && d->applied == 0);
    char long_text[PATCH_TEXT_MAX + 1];
    memset(long_text, 'a', sizeof(long_text) - 1);
    long_text[sizeof(long_text) - 1] = '\0';
    patch_define(ps, 9, long_text, "x");
    assert(patch_descriptor(ps)->id == 8);
    patch_define(ps, 0, "x.c", "x");
    assert(patch_descriptor(ps)->id == 8);
    patch_set_lines(ps, 5, 4);
    assert(patch_descriptor(ps)->line_start == 0);
    patch_set_lines(ps, 5, 9);
    assert(patch_descriptor(ps)->line_end == 9);
    patch_set_applied(ps, 2);
    assert(patch_descriptor(ps)->applied == 0);
    patch_set_applied(ps, 1);
    assert(patch_descriptor(ps)->applied == 1);

    for (int i = 0; i < 200; i++) patch_run(ps);
    assert(patch_descriptor(ps)->applied == 1);
    patch_init(NULL);
    patch_cleanup(NULL);
}

static void test_patches(void) {
    patches_init(patches_module_state());
    PatchesState* ps = patches_module_state();
    assert(patches_count(ps) == 0 && ps->next_id == 1);

    PatchReportMsg good = good_patch();
    Message msg = notify(&good, sizeof(good));
    assert(patches_handle_message(&msg) == 0);
    assert(patches_count(ps) == 1);
    assert(ps->applied_count == 1); /* exact on append */
    assert(ps->next_id == 8);

    /* Duplicate id rejects, state untouched. */
    assert(patches_handle_message(&msg) == -1);
    assert(patches_count(ps) == 1);

    PatchReportMsg second = good;
    second.id = 2;
    second.applied = 0;
    msg = notify(&second, sizeof(second));
    assert(patches_handle_message(&msg) == 0);
    assert(ps->applied_count == 1 && ps->next_id == 8);

    assert(patches_set_applied(ps, 2, 2) == -1);
    assert(patches_set_applied(ps, 99, 1) == -1);
    assert(patches_set_applied(ps, 2, 1) == 0);
    assert(ps->applied_count == 2);
    assert(patches_set_applied(ps, 7, 0) == 0);
    assert(ps->applied_count == 1);

    /* Explicit add: invalid/duplicate/full reject, no id
     * is invented. */
    PatchDescriptor d;
    memset(&d, 0, sizeof(d));
    d.id = 0;
    strcpy(d.target_file, "x.c");
    assert(patches_add(ps, &d) == -1);
    d.id = INT_MAX;
    assert(patches_add(ps, &d) == -1);
    d.id = 7;
    assert(patches_add(ps, &d) == -1);
    d.id = 9;
    d.applied = 3;
    assert(patches_add(ps, &d) == -1);
    d.applied = 0;
    d.line_start = 3;
    d.line_end = 2;
    assert(patches_add(ps, &d) == -1);
    d.line_start = 0;
    d.line_end = 0;
    while (patches_count(ps) < PATCHES_MAX) {
        d.id = 1000 + patches_count(ps);
        assert(patches_add(ps, &d) >= 0);
    }
    d.id = 99999;
    assert(patches_add(ps, &d) == -1);
    msg = notify(&second, sizeof(second));
    second.id = 88888;
    msg = notify(&second, sizeof(second));
    assert(patches_handle_message(&msg) == -1);

    for (int i = 0; i < 200; i++) patches_run(ps);
    assert(ps->applied_count == 1);
    patches_init(NULL);
    patches_cleanup(NULL);
}

static void test_review(void) {
    review_init(review_module_state());
    ReviewState* rs = review_module_state();
    assert(review_descriptor(rs) == NULL);
    assert(sizeof(ReviewReportMsg) <= MAX_MESSAGE_SIZE);

    ReviewReportMsg good = good_review();
    Message msg = notify(&good, sizeof(good));
    assert(review_handle_message(&msg) == 0);
    const ReviewDescriptor* d = review_descriptor(rs);
    assert(d && d->id == 3 && d->severity == 2);
    assert(strcmp(d->target, "patch.c") == 0);
    assert(strcmp(d->finding, "truncates target") == 0);
    assert(d->resolved == 0);

    ReviewReportMsg bad = good;
    bad.severity = -1;
    msg = notify(&bad, sizeof(bad));
    assert(review_handle_message(&msg) == -1);
    bad = good;
    bad.resolved = -1;
    msg = notify(&bad, sizeof(bad));
    assert(review_handle_message(&msg) == -1);
    bad = good;
    memset(bad.target, 0, sizeof(bad.target));
    msg = notify(&bad, sizeof(bad));
    assert(review_handle_message(&msg) == -1);
    bad = good;
    bad.finding[30] = 'x';
    msg = notify(&bad, sizeof(bad));
    assert(review_handle_message(&msg) == -1);
    assert(review_descriptor(rs)->id == 3);

    /* Explicit define resets stale resolved. */
    review_set_resolved(rs, 1);
    assert(review_descriptor(rs)->resolved == 1);
    review_define(rs, 4, "track.c", "", 0);
    d = review_descriptor(rs);
    assert(d->id == 4 && d->resolved == 0);
    assert(d->finding[0] == '\0');
    review_define(rs, 5, "x.c", "y", -2);
    assert(review_descriptor(rs)->id == 4);
    review_set_resolved(rs, 7);
    assert(review_descriptor(rs)->resolved == 0);

    for (int i = 0; i < 200; i++) review_run(rs);
    assert(review_descriptor(rs)->resolved == 0);
    review_init(NULL);
    review_cleanup(NULL);
}

static void test_reviews(void) {
    reviews_init(reviews_module_state());
    ReviewsState* rs = reviews_module_state();

    ReviewReportMsg good = good_review();
    Message msg = notify(&good, sizeof(good));
    assert(reviews_handle_message(&msg) == 0);
    assert(reviews_count(rs) == 1);
    assert(rs->unresolved_count == 1);
    assert(rs->next_id == 4);
    assert(reviews_handle_message(&msg) == -1); /* duplicate */

    ReviewReportMsg second = good;
    second.id = 10;
    second.resolved = 1;
    msg = notify(&second, sizeof(second));
    assert(reviews_handle_message(&msg) == 0);
    assert(rs->unresolved_count == 1 && rs->next_id == 11);

    assert(reviews_set_resolved(rs, 3, 5) == -1);
    assert(reviews_set_resolved(rs, 42, 1) == -1);
    assert(reviews_set_resolved(rs, 3, 1) == 0);
    assert(rs->unresolved_count == 0);

    ReviewDescriptor d;
    memset(&d, 0, sizeof(d));
    strcpy(d.target, "x.c");
    d.id = 0;
    assert(reviews_add(rs, &d) == -1);
    d.id = INT_MAX;
    assert(reviews_add(rs, &d) == -1);
    d.id = 20;
    d.severity = -1;
    assert(reviews_add(rs, &d) == -1);
    d.severity = 0;
    while (reviews_count(rs) < REVIEWS_MAX) {
        d.id = 1000 + reviews_count(rs);
        assert(reviews_add(rs, &d) >= 0);
    }
    d.id = 99999;
    assert(reviews_add(rs, &d) == -1);

    for (int i = 0; i < 200; i++) reviews_run(rs);
    assert(rs->unresolved_count == REVIEWS_MAX - 2);
    reviews_init(NULL);
    reviews_cleanup(NULL);
}

static void test_track(void) {
    track_init(track_module_state());
    TrackState* ts = track_module_state();
    assert(track_count(ts) == 0);
    assert(sizeof(TrackReportMsg) <= MAX_MESSAGE_SIZE);

    TrackReportMsg good = good_track();
    Message msg = notify(&good, sizeof(good));
    assert(track_handle_message(&msg) == 0);
    assert(track_count(ts) == 1 && ts->tracking_id == 1);
    TrackedItem* item = track_get(ts, 1);
    assert(item && strcmp(item->label, "handlers_live") == 0);
    assert(item->value == 150 && item->is_active == 1);
    assert(item->timestamp == (time_t)1700000000);
    assert(ts->last_update == (time_t)1700000000);

    /* Duplicate label rejects. */
    assert(track_handle_message(&msg) == -1);
    assert(track_count(ts) == 1);

    TrackReportMsg bad = good;
    strcpy(bad.label, "other");
    bad.timestamp = -1;
    msg = notify(&bad, sizeof(bad));
    assert(track_handle_message(&msg) == -1);
    bad = good;
    strcpy(bad.label, "other");
    bad.is_active = 2;
    msg = notify(&bad, sizeof(bad));
    assert(track_handle_message(&msg) == -1);
    bad = good;
    memset(bad.label, 0, sizeof(bad.label));
    msg = notify(&bad, sizeof(bad));
    assert(track_handle_message(&msg) == -1);
    assert(track_count(ts) == 1);

    /* Explicit start/update/stop are exact; duplicate
     * and over-long labels reject. */
    assert(track_start(ts, "handlers_live", 1) == -1);
    char long_label[MAX_TRACK_LABEL + 1];
    memset(long_label, 'a', sizeof(long_label) - 1);
    long_label[sizeof(long_label) - 1] = '\0';
    assert(track_start(ts, long_label, 1) == -1);
    assert(track_start(ts, "", 1) == -1);
    int id = track_start(ts, "dummy_left", 119);
    assert(id == 2);
    assert(track_get(ts, id)->is_active == 1);
    assert(track_update(ts, id, 118) == 0);
    assert(track_get(ts, id)->value == 118);
    assert(track_stop(ts, id) == 0);
    assert(track_update(ts, id, 1) == -1);
    assert(track_stop(ts, id) == -1);
    assert(track_get(ts, 99) == NULL);

    while (track_count(ts) < MAX_TRACKED_ITEMS) {
        char label[MAX_TRACK_LABEL];
        snprintf(label, sizeof(label), "item_%d", track_count(ts));
        assert(track_start(ts, label, 0) > 0);
    }
    assert(track_start(ts, "one_too_many", 0) == -1);
    TrackReportMsg extra = good;
    strcpy(extra.label, "one_too_many");
    msg = notify(&extra, sizeof(extra));
    assert(track_handle_message(&msg) == -1);

    for (int i = 0; i < 200; i++) track_run(ts);
    assert(track_count(ts) == MAX_TRACKED_ITEMS);
    track_init(NULL);
    track_cleanup(NULL);
}

static void test_tracking(void) {
    tracking_init(tracking_module_state());
    TrackingState* ts = tracking_module_state();
    assert(ts->session_count == 0);
    assert(ts->is_logging == 0); /* not invented */
    assert(ts->next_session_id == 1);
    assert(sizeof(TrackingReportMsg) <= MAX_MESSAGE_SIZE);

    TrackingReportMsg good = good_tracking();
    Message msg = notify(&good, sizeof(good));
    assert(tracking_handle_message(&msg) == 0);
    assert(ts->session_count == 1);
    assert(ts->total_tracked == 6);
    assert(ts->is_logging == 1);
    assert(ts->next_session_id == 6);
    assert(tracking_active_count(ts) == 1);
    assert(tracking_handle_message(&msg) == -1); /* duplicate */

    TrackingReportMsg bad = good;
    bad.session_id = 6;
    bad.ended_at = 1700000100; /* active with end time */
    msg = notify(&bad, sizeof(bad));
    assert(tracking_handle_message(&msg) == -1);
    bad = good;
    bad.session_id = 6;
    bad.is_active = 0;
    bad.started_at = 200;
    bad.ended_at = 100; /* ends before it starts */
    msg = notify(&bad, sizeof(bad));
    assert(tracking_handle_message(&msg) == -1);
    bad = good;
    bad.session_id = 6;
    bad.item_count = -1;
    msg = notify(&bad, sizeof(bad));
    assert(tracking_handle_message(&msg) == -1);
    bad = good;
    bad.session_id = 6;
    bad.is_logging = 2;
    msg = notify(&bad, sizeof(bad));
    assert(tracking_handle_message(&msg) == -1);
    assert(ts->session_count == 1 && ts->total_tracked == 6);

    /* Explicit begin/end exact; logging untouched. */
    assert(tracking_begin(ts, "") == -1);
    char long_desc[65];
    memset(long_desc, 'a', sizeof(long_desc) - 1);
    long_desc[sizeof(long_desc) - 1] = '\0';
    assert(tracking_begin(ts, long_desc) == -1);
    int id = tracking_begin(ts, "explicit");
    assert(id == 6);
    assert(ts->is_logging == 1);
    char out[128];
    assert(tracking_summarize(ts, id, out, sizeof(out)) > 0);
    assert(strstr(out, "ACTIVE") != NULL);
    assert(tracking_end(ts, id) == 0);
    assert(tracking_end(ts, id) == -1);
    assert(tracking_summarize(ts, 999, out, sizeof(out)) == -1);

    while (ts->session_count < MAX_TRACKING_SESSIONS) {
        assert(tracking_begin(ts, "fill") > 0);
    }
    assert(tracking_begin(ts, "one_too_many") == -1);
    TrackingReportMsg extra = good;
    extra.session_id = 500;
    msg = notify(&extra, sizeof(extra));
    assert(tracking_handle_message(&msg) == -1);

    for (int i = 0; i < 200; i++) tracking_run(ts);
    assert(ts->total_tracked == 6);
    tracking_init(NULL);
    tracking_cleanup(NULL);
}

int main(void) {
    test_patch();
    test_patches();
    test_review();
    test_reviews();
    test_track();
    test_tracking();
    printf("change handler tests passed\n");
    return 0;
}
