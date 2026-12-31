/* tests/test_knowledge_assertions.c — canonical assertion API (Milestone C).
 *
 * Covers design §11.1 (tests/test_knowledge_assertions.c): add/get/query_all
 * (multi-result, insertion order, retracted-excluded-by-default, status
 * filters), status transitions, supersede/retract with history preserved,
 * duplicate-submission behavior, invalid input, the 4096 cap, KG v2
 * round-trip, and v1 migration (legacy provenance, malformed/truncated
 * files fail with rollback).
 *
 * Actual behavior recorded here, not assumed:
 * - Duplicate submission is NOT deduplicated: adding the same triple twice
 *   creates two assertions with distinct ids (the store has no dedup rule;
 *   only functional/polarity conflicts are detected).
 * - Invalid assertion statuses are rejected at the API boundary
 *   (#295); a valid submitted status on add is ignored and stored
 *   PROPOSED (truth hardening, 2026-12-29); set_status to ACCEPTED
 *   always fails; only the v2 loader restores an ACCEPTED record.
 * - kg_assert_supersede sets the link BOTH ways (old.supersedes_id = new,
 *   new.supersedes_id = old).
 */
#include "knowledge_graph.h"

#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

static char tmpdir[256];

static void write_file(const char *path, const char *content) {
    FILE *f = fopen(path, "w");
    assert(f != NULL);
    assert(fputs(content, f) >= 0);
    assert(fclose(f) == 0);
}

/* An assertion with sane defaults; the caller overrides what it needs. */
static Assertion mk(const char *s, const char *p, const char *o) {
    Assertion a;
    memset(&a, 0, sizeof(a));
    assert(strlen(s) < sizeof(a.subject));
    assert(strlen(p) < sizeof(a.predicate));
    assert(strlen(o) < sizeof(a.object));
    strcpy(a.subject, s);
    strcpy(a.predicate, p);
    strcpy(a.object, o);
    a.category = ASSERT_TESTIMONIAL;
    a.source_type = SRC_USER_TEACH;
    strcpy(a.source_id, "test");
    strcpy(a.method, "test");
    a.episode_id = -1;
    a.confidence = 0.9f;
    a.status = ASSERT_ACCEPTED;
    a.supersedes_id = -1;
    a.retracts_id = -1;
    a.premise_count = 0;
    return a;
}

static void test_add_get_query(void) {
    assert(kg_init() == 0);

    Assertion a = mk("oak", "is_a", "tree");
    int64_t id1 = kg_assert_add(&a);
    assert(id1 > 0);

    Assertion got;
    assert(kg_assert_get((uint64_t)id1, &got) == 0);
    assert(strcmp(got.subject, "oak") == 0);
    assert(strcmp(got.predicate, "is_a") == 0);
    assert(strcmp(got.object, "tree") == 0);
    assert(got.category == ASSERT_TESTIMONIAL);
    assert(got.source_type == SRC_USER_TEACH);
    assert(strcmp(got.source_id, "test") == 0);
    assert(got.confidence == 0.9f);
    /* mk() submits ASSERT_ACCEPTED; the store forces PROPOSED. */
    assert(got.status == ASSERT_PROPOSED);
    assert(got.episode_id == -1);
    assert(got.supersedes_id == -1);
    assert(got.retracts_id == -1);
    assert(got.created_at != 0 && got.updated_at != 0);

    /* Unknown id / NULL out. */
    assert(kg_assert_get(999999, &got) == -1);
    assert(kg_assert_get((uint64_t)id1, NULL) == -1);
    assert(kg_assert_get(0, &got) == -1);

    /* Multi-result query: insertion order, wildcards. */
    Assertion b = mk("oak", "property", "deciduous");
    b.category = ASSERT_EMPIRICAL;
    b.confidence = 0.85f;
    int64_t id2 = kg_assert_add(&b);
    assert(id2 > id1);
    Assertion c = mk("oak", "property", "tall");
    int64_t id3 = kg_assert_add(&c);
    assert(id3 > id2);
    Assertion d = mk("birch", "is_a", "tree");
    int64_t id4 = kg_assert_add(&d);
    assert(id4 > id3);

    Assertion out[8];
    int n = kg_assert_query_all("oak", NULL, NULL, -1, out, 8);
    assert(n == 3);
    assert(out[0].id == (uint64_t)id1);
    assert(out[1].id == (uint64_t)id2);
    assert(out[2].id == (uint64_t)id3);

    n = kg_assert_query_all(NULL, "is_a", "tree", -1, out, 8);
    assert(n == 2);
    assert(out[0].id == (uint64_t)id1);
    assert(out[1].id == (uint64_t)id4);

    n = kg_assert_query_all("oak", "property", NULL, -1, out, 8);
    assert(n == 2);

    /* Exact-status filter: all four entered PROPOSED. */
    n = kg_assert_query_all(NULL, NULL, NULL, ASSERT_ACCEPTED, out, 8);
    assert(n == 0);
    n = kg_assert_query_all(NULL, NULL, NULL, ASSERT_PROPOSED, out, 8);
    assert(n == 4);

    /* max_out bounds the result. */
    n = kg_assert_query_all(NULL, NULL, NULL, -1, out, 2);
    assert(n == 2);
    assert(out[0].id == (uint64_t)id1);
    assert(out[1].id == (uint64_t)id2);

    /* Bad query input. */
    assert(kg_assert_query_all(NULL, NULL, NULL, -1, NULL, 8) == -1);
    assert(kg_assert_query_all(NULL, NULL, NULL, -1, out, 0) == -1);
    assert(kg_assert_query_all(NULL, NULL, NULL, -1, out, -3) == -1);
    assert(kg_assert_query_all(NULL, NULL, NULL, 99, out, 8) == -1);
    assert(kg_assert_query_all(NULL, NULL, NULL, 0, out, 8) == -1);

    /* No matches is a count of 0, not an error. */
    n = kg_assert_query_all("missing", NULL, NULL, -1, out, 8);
    assert(n == 0);

    kg_cleanup();
}

static void test_status_transitions(void) {
    assert(kg_init() == 0);
    Assertion a = mk("water", "is_a", "liquid");
    int64_t id = kg_assert_add(&a);
    assert(id > 0);

    /* PROPOSED <-> DISPUTED transitions keep the record; promotion
     * to ACCEPTED is fail-closed (truth hardening). */
    assert(kg_assert_set_status((uint64_t)id, ASSERT_PROPOSED, NULL) == 0);
    Assertion got;
    assert(kg_assert_get((uint64_t)id, &got) == 0);
    assert(got.status == ASSERT_PROPOSED);
    assert(strcmp(got.subject, "water") == 0);
    assert(kg_assert_set_status((uint64_t)id, ASSERT_DISPUTED, NULL) == 0);
    assert(kg_assert_get((uint64_t)id, &got) == 0);
    assert(got.status == ASSERT_DISPUTED);
    assert(kg_assert_set_status((uint64_t)id, ASSERT_ACCEPTED, NULL) == -1);
    assert(kg_assert_get((uint64_t)id, &got) == 0);
    assert(got.status == ASSERT_DISPUTED); /* unchanged: no promotion */

    /* Retracting to RETRACTED requires a reason. */
    assert(kg_assert_set_status((uint64_t)id, ASSERT_RETRACTED, NULL) == -1);
    assert(kg_assert_set_status((uint64_t)id, ASSERT_RETRACTED, "") == -1);
    assert(kg_assert_get((uint64_t)id, &got) == 0);
    assert(got.status == ASSERT_DISPUTED); /* unchanged after rejected calls */
    assert(kg_assert_set_status((uint64_t)id, ASSERT_RETRACTED, "wrong") == 0);
    assert(kg_assert_get((uint64_t)id, &got) == 0);
    assert(got.status == ASSERT_RETRACTED);
    assert(strcmp(got.retraction_reason, "wrong") == 0);

    /* Retracted is excluded by default, visible only with the filter. */
    Assertion out[4];
    assert(kg_assert_query_all("water", NULL, NULL, -1, out, 4) == 0);
    assert(kg_assert_query_all("water", NULL, NULL, ASSERT_RETRACTED, out, 4) == 1);
    assert(out[0].id == (uint64_t)id);
    assert(kg_assert_query_all("water", NULL, NULL, ASSERT_ACCEPTED, out, 4) == 0);

    /* Leaving RETRACTED to PROPOSED clears the reason (history stays
     * in the record); leaving it to ACCEPTED is still refused. */
    assert(kg_assert_set_status((uint64_t)id, ASSERT_ACCEPTED, NULL) == -1);
    assert(kg_assert_set_status((uint64_t)id, ASSERT_PROPOSED, NULL) == 0);
    assert(kg_assert_get((uint64_t)id, &got) == 0);
    assert(got.status == ASSERT_PROPOSED);
    assert(got.retraction_reason[0] == '\0');

    /* kg_assert_retract: reason required, recorded, idempotent re-retract. */
    assert(kg_assert_retract((uint64_t)id, NULL) == -1);
    assert(kg_assert_retract((uint64_t)id, "") == -1);
    assert(kg_assert_retract((uint64_t)id, "superseded by measurement") == 0);
    assert(kg_assert_get((uint64_t)id, &got) == 0);
    assert(got.status == ASSERT_RETRACTED);
    assert(strcmp(got.retraction_reason, "superseded by measurement") == 0);
    assert(kg_assert_retract((uint64_t)id, "second reason") == 0);
    assert(kg_assert_get((uint64_t)id, &got) == 0);
    assert(got.status == ASSERT_RETRACTED);
    assert(strcmp(got.retraction_reason, "second reason") == 0);

    /* Invalid status / unknown id. */
    assert(kg_assert_set_status((uint64_t)id, (AssertionStatus)0, NULL) == -1);
    assert(kg_assert_set_status((uint64_t)id, (AssertionStatus)99, NULL) == -1);
    assert(kg_assert_set_status(424242, ASSERT_ACCEPTED, NULL) == -1);
    assert(kg_assert_retract(424242, "nope") == -1);

    kg_cleanup();
}

static void test_supersede(void) {
    assert(kg_init() == 0);
    Assertion old_a = mk("iron", "property", "magnetic");
    old_a.confidence = 0.7f;
    int64_t old_id = kg_assert_add(&old_a);
    assert(old_id > 0);
    Assertion new_a = mk("iron", "property", "magnetic");
    new_a.confidence = 0.95f;
    new_a.source_type = SRC_SENSOR;
    int64_t new_id = kg_assert_add(&new_a);
    assert(new_id > old_id);

    assert(kg_assert_supersede((uint64_t)old_id, (uint64_t)new_id) == 0);

    /* History preserved: the old assertion still exists, retracted, with
     * its original triple and confidence intact. */
    Assertion got_old, got_new;
    assert(kg_assert_get((uint64_t)old_id, &got_old) == 0);
    assert(got_old.status == ASSERT_RETRACTED);
    assert(strcmp(got_old.subject, "iron") == 0);
    assert(strcmp(got_old.object, "magnetic") == 0);
    assert(got_old.confidence == 0.7f);
    assert(strcmp(got_old.retraction_reason, "superseded") == 0);
    /* The link is set BOTH ways. */
    assert(got_old.supersedes_id == new_id);
    assert(kg_assert_get((uint64_t)new_id, &got_new) == 0);
    assert(got_new.status == ASSERT_PROPOSED); /* runtime add: candidate */
    assert(got_new.supersedes_id == old_id);
    assert(got_new.confidence == 0.95f);

    /* Retracted-by-default exclusion applies to the superseded record. */
    Assertion out[4];
    assert(kg_assert_query_all("iron", "property", "magnetic", -1, out, 4) == 1);
    assert(out[0].id == (uint64_t)new_id);
    assert(kg_assert_query_all("iron", "property", "magnetic",
                               ASSERT_RETRACTED, out, 4) == 1);
    assert(out[0].id == (uint64_t)old_id);

    /* Rejections: self, missing ids, already-retracted old. */
    assert(kg_assert_supersede((uint64_t)new_id, (uint64_t)new_id) == -1);
    assert(kg_assert_supersede(424242, (uint64_t)new_id) == -1);
    assert(kg_assert_supersede((uint64_t)new_id, 424242) == -1);
    assert(kg_assert_supersede((uint64_t)old_id, (uint64_t)new_id) == -1);

    /* A retracted assertion cannot be resurrected as a replacement. */
    Assertion retired = mk("iron", "property", "conductive");
    int64_t retired_id = kg_assert_add(&retired);
    assert(retired_id > 0);
    assert(kg_assert_retract((uint64_t)retired_id, "measurement invalidated") == 0);
    Assertion candidate = mk("iron", "property", "conductive");
    int64_t candidate_id = kg_assert_add(&candidate);
    assert(candidate_id > retired_id);
    Assertion before_retired, before_candidate;
    assert(kg_assert_get((uint64_t)retired_id, &before_retired) == 0);
    assert(kg_assert_get((uint64_t)candidate_id, &before_candidate) == 0);
    assert(kg_assert_supersede((uint64_t)candidate_id,
                               (uint64_t)retired_id) == -1);
    assert(kg_assert_get((uint64_t)retired_id, &got_old) == 0);
    assert(kg_assert_get((uint64_t)candidate_id, &got_new) == 0);
    assert(got_old.status == before_retired.status);
    assert(strcmp(got_old.retraction_reason,
                  before_retired.retraction_reason) == 0);
    assert(got_old.supersedes_id == before_retired.supersedes_id);
    assert(got_new.supersedes_id == before_candidate.supersedes_id);

    /* A replacement already linked to an earlier revision cannot have its
     * single provenance pointer silently overwritten by another old claim. */
    Assertion earlier = mk("copper", "property", "conductive");
    int64_t earlier_id = kg_assert_add(&earlier);
    Assertion first_replacement = mk("copper", "property", "conductive");
    int64_t first_replacement_id = kg_assert_add(&first_replacement);
    Assertion competing_old = mk("copper", "property", "conductive");
    int64_t competing_old_id = kg_assert_add(&competing_old);
    assert(earlier_id > 0 && first_replacement_id > earlier_id);
    assert(competing_old_id > first_replacement_id);
    assert(kg_assert_supersede((uint64_t)earlier_id,
                               (uint64_t)first_replacement_id) == 0);
    Assertion linked_before;
    assert(kg_assert_get((uint64_t)first_replacement_id, &linked_before) == 0);
    assert(kg_assert_supersede((uint64_t)competing_old_id,
                               (uint64_t)first_replacement_id) == -1);
    assert(kg_assert_get((uint64_t)first_replacement_id, &got_new) == 0);
    assert(got_new.supersedes_id == linked_before.supersedes_id);
    assert(kg_assert_get((uint64_t)competing_old_id, &got_old) == 0);
    /* Untouched by the rejected supersede; runtime adds enter PROPOSED
     * (truth hardening), so it was never ACCEPTED to begin with. */
    assert(got_old.status == ASSERT_PROPOSED);
    assert(got_old.supersedes_id == -1);

    kg_cleanup();
}

static void test_duplicate_submission(void) {
    assert(kg_init() == 0);
    /* ACTUAL behavior: no dedup. The same triple twice creates two
     * assertions with distinct ids; both are queryable. */
    Assertion a = mk("oak", "related", "forest");
    int64_t id1 = kg_assert_add(&a);
    int64_t id2 = kg_assert_add(&a);
    assert(id1 > 0 && id2 > 0 && id2 != id1);
    Assertion out[4];
    assert(kg_assert_query_all("oak", "related", "forest", -1, out, 4) == 2);
    assert(out[0].id == (uint64_t)id1);
    assert(out[1].id == (uint64_t)id2);
    printf("[assertions] duplicate submission: same triple -> two ids "
           "(%lld, %lld); no dedup\n",
           (long long)id1, (long long)id2);
    kg_cleanup();
}

static void test_invalid_input(void) {
    assert(kg_init() == 0);
    assert(kg_assert_add(NULL) == -1);

    Assertion base = mk("s", "p", "o");

    Assertion bad = base;
    bad.subject[0] = '\0';
    assert(kg_assert_add(&bad) == -1);
    bad = base;
    bad.predicate[0] = '\0';
    assert(kg_assert_add(&bad) == -1);
    bad = base;
    bad.object[0] = '\0';
    assert(kg_assert_add(&bad) == -1);

    /* Overlong fields (must be NUL-terminated inside the field). */
    bad = base;
    memset(bad.subject, 'x', sizeof(bad.subject));
    assert(kg_assert_add(&bad) == -1);
    bad = base;
    memset(bad.predicate, 'x', sizeof(bad.predicate));
    assert(kg_assert_add(&bad) == -1);
    bad = base;
    memset(bad.object, 'x', sizeof(bad.object));
    assert(kg_assert_add(&bad) == -1);
    bad = base;
    memset(bad.source_id, 'x', sizeof(bad.source_id));
    assert(kg_assert_add(&bad) == -1);
    bad = base;
    memset(bad.method, 'x', sizeof(bad.method));
    assert(kg_assert_add(&bad) == -1);

    /* Confidence: NaN, ±Inf, out of [0,1]. */
    bad = base;
    bad.confidence = NAN;
    assert(kg_assert_add(&bad) == -1);
    bad = base;
    bad.confidence = INFINITY;
    assert(kg_assert_add(&bad) == -1);
    bad = base;
    bad.confidence = -INFINITY;
    assert(kg_assert_add(&bad) == -1);
    bad = base;
    bad.confidence = 1.5f;
    assert(kg_assert_add(&bad) == -1);
    bad = base;
    bad.confidence = -0.1f;
    assert(kg_assert_add(&bad) == -1);

    /* Out-of-range enums and counters. */
    bad = base;
    bad.category = (AssertionCategory)0;
    assert(kg_assert_add(&bad) == -1);
    bad = base;
    bad.category = (AssertionCategory)5;
    assert(kg_assert_add(&bad) == -1);
    bad = base;
    bad.source_type = (AssertionSourceType)0;
    assert(kg_assert_add(&bad) == -1);
    bad = base;
    bad.source_type = (AssertionSourceType)(SRC_LEARNING + 1);
    assert(kg_assert_add(&bad) == -1);
    bad = base;
    bad.premise_count = 1;
    bad.premise_ids[0] = 0;
    assert(kg_assert_add(&bad) == -1);
    bad = base;
    bad.premise_count = 1;
    bad.premise_ids[0] = UINT64_MAX;
    assert(kg_assert_add(&bad) == -1);
    bad = base;
    bad.premise_count = 5;
    assert(kg_assert_add(&bad) == -1);
    bad = base;
    bad.premise_count = -1;
    assert(kg_assert_add(&bad) == -1);
    bad = base;
    bad.episode_id = -2;
    assert(kg_assert_add(&bad) == -1);
    bad = base;
    bad.supersedes_id = -2;
    assert(kg_assert_add(&bad) == -1);

    /* Boundary confidences 0 and 1 are valid. */
    bad = base;
    bad.confidence = 0.0f;
    assert(kg_assert_add(&bad) > 0);
    bad = base;
    bad.confidence = 1.0f;
    strcpy(bad.subject, "s2");
    assert(kg_assert_add(&bad) > 0);

    /* Invalid status is rejected (#295) rather than silently converted
     * into a seemingly valid PROPOSED assertion; valid submitted
     * statuses are ignored and stored PROPOSED (truth hardening). */
    bad = base;
    strcpy(bad.subject, "s3");
    bad.status = (AssertionStatus)99;
    assert(kg_assert_add(&bad) == -1);

    /* Nothing invalid got stored: only the 2 valid boundary adds above. */
    Assertion out[8];
    assert(kg_assert_query_all(NULL, NULL, NULL, -1, out, 8) == 2);

    kg_cleanup();
}

static void test_truth_hardening(void) {
    assert(kg_init() == 0);
    /* Slice 1: submitted ACCEPTED/DISPUTED/RETRACTED all enter
     * PROPOSED (no conflict here: distinct subjects). */
    const AssertionStatus submitted[3] = {ASSERT_ACCEPTED, ASSERT_DISPUTED,
                                          ASSERT_RETRACTED};
    const char *subjects[3] = {"truth-a", "truth-b", "truth-c"};
    for (int i = 0; i < 3; i++) {
        Assertion a = mk(subjects[i], "property", "candidate");
        a.status = submitted[i];
        int64_t id = kg_assert_add(&a);
        assert(id > 0);
        Assertion got;
        assert(kg_assert_get((uint64_t)id, &got) == 0);
        assert(got.status == ASSERT_PROPOSED);
        /* Slice 2: promotion is fail-closed, record unchanged. */
        assert(kg_assert_set_status((uint64_t)id, ASSERT_ACCEPTED,
                                    "because I said so") == -1);
        assert(kg_assert_get((uint64_t)id, &got) == 0);
        assert(got.status == ASSERT_PROPOSED);
    }
    /* Slice 3: status-aware query. PROPOSED-only is invisible to an
     * ACCEPTED read, visible to PROPOSED / any-non-retracted reads;
     * legacy kg_query stays status-blind for compat. */
    char *hit = kg_query_status("truth-a", "property", "candidate",
                                ASSERT_ACCEPTED);
    assert(hit == NULL);
    hit = kg_query_status("truth-a", "property", "candidate",
                          ASSERT_PROPOSED);
    assert(hit != NULL && strcmp(hit, "candidate") == 0);
    free(hit);
    hit = kg_query_status("truth-a", NULL, NULL, -1);
    assert(hit != NULL);
    free(hit);
    assert(kg_query_status("truth-a", NULL, NULL, 99) == NULL);
    assert(kg_query_status(NULL, NULL, NULL, -1) == NULL);
    hit = kg_query("truth-a", "property", "candidate");
    assert(hit != NULL);
    free(hit);
    /* Retracted: excluded from -1, visible only as RETRACTED. */
    Assertion out[4];
    assert(kg_assert_query_all("truth-b", NULL, NULL, -1, out, 4) == 1);
    assert(kg_assert_retract(out[0].id, "wrong") == 0);
    assert(kg_query_status("truth-b", NULL, NULL, -1) == NULL);
    hit = kg_query_status("truth-b", NULL, NULL, ASSERT_RETRACTED);
    assert(hit != NULL);
    free(hit);
    /* The v2 loader still restores an already-ACCEPTED record
     * (standing rule: current-format records are not rewritten). */
    char path[300];
    snprintf(path, sizeof(path), "%s/kg-accepted.dat", tmpdir);
    write_file(path,
               "# AGI-KG 2\n"
               "9001\ttruth-d\tproperty\tsettled\t4\t1\tfixture\tfixture"
               "\t-1\t0.9\t2\t1700000000\t1700000000\t-1\t-1\t0,0,0,0\t\t\n");
    assert(kg_load(path) == 1);
    Assertion got;
    assert(kg_assert_get(9001, &got) == 0);
    assert(got.status == ASSERT_ACCEPTED);
    hit = kg_query_status("truth-d", NULL, NULL, ASSERT_ACCEPTED);
    assert(hit != NULL && strcmp(hit, "settled") == 0);
    free(hit);
    printf("[assertions] truth hardening: PROPOSED entry enforced, "
           "promotion fail-closed, status-aware query, v2 ACCEPTED "
           "restore intact\n");
    kg_cleanup();
}

static void test_cap(void) {
    assert(KG_MAX_ASSERTIONS == 4096);
    assert(kg_init() == 0);
    clock_t start = clock();
    for (int i = 0; i < KG_MAX_ASSERTIONS; i++) {
        char subj[32];
        snprintf(subj, sizeof(subj), "cap%04d", i);
        Assertion a = mk(subj, "related", "capnode");
        a.confidence = 0.5f;
        int64_t id = kg_assert_add(&a);
        assert(id == (int64_t)(i + 1));
    }
    double elapsed = (double)(clock() - start) / CLOCKS_PER_SEC;
    printf("[assertions] 4096-add cap loop: %.2fs\n", elapsed);
    /* The 4097th add fails at the cap. */
    Assertion extra = mk("cap-extra", "related", "capnode");
    assert(kg_assert_add(&extra) == -1);
    Assertion out[2];
    assert(kg_assert_query_all("cap0000", NULL, NULL, -1, out, 2) == 1);
    kg_cleanup();
}

static void test_v2_round_trip(void) {
    assert(kg_init() == 0);

    Assertion a = mk("oak", "is_a", "tree");
    a.category = ASSERT_FORMAL;
    a.confidence = 0.95f;
    int64_t id1 = kg_assert_add(&a);
    assert(id1 > 0);

    /* Derived assertion with premises + derivation method. */
    Assertion d = mk("oak", "causes", "shade");
    d.category = ASSERT_INTERPRETIVE;
    d.source_type = SRC_INFERENCE;
    strcpy(d.method, "transitive-closure");
    strcpy(d.derivation_method, "transitive-closure");
    d.premise_ids[0] = (uint64_t)id1;
    d.premise_count = 1;
    d.confidence = 0.42f;
    int64_t id2 = kg_assert_add(&d);
    assert(id2 > 0);

    /* Functional conflict pair -> both DISPUTED, one dispute record. */
    Assertion shrub_a = mk("oak", "is_a", "shrub");
    shrub_a.confidence = 0.6f;
    int64_t id3 = kg_assert_add(&shrub_a);
    assert(id3 > 0);
    assert(kg_dispute_count() == 1);

    /* Retracted assertion with a reason. */
    Assertion r = mk("elm", "is_a", "tree");
    int64_t id4 = kg_assert_add(&r);
    assert(id4 > 0);
    assert(kg_assert_retract((uint64_t)id4, "misidentified") == 0);

    char path[300];
    snprintf(path, sizeof(path), "%s/kg-v2.dat", tmpdir);
    assert(kg_save(path) == 0);

    /* The file starts with the v2 header. */
    FILE *f = fopen(path, "r");
    assert(f != NULL);
    char header[64];
    assert(fgets(header, sizeof(header), f) != NULL);
    assert(strcmp(header, "# AGI-KG 2\n") == 0);
    assert(fclose(f) == 0);

    kg_cleanup();
    assert(kg_load(path) == 1);

    Assertion got;
    assert(kg_assert_get((uint64_t)id1, &got) == 0);
    assert(got.confidence == 0.95f);
    assert(got.status == ASSERT_DISPUTED); /* conflicted with the shrub */
    assert(got.category == ASSERT_FORMAL);
    assert(kg_assert_get((uint64_t)id2, &got) == 0);
    assert(got.confidence == 0.42f);
    assert(got.premise_count == 1);
    assert(got.premise_ids[0] == (uint64_t)id1);
    assert(strcmp(got.derivation_method, "transitive-closure") == 0);
    assert(got.source_type == SRC_INFERENCE);
    assert(kg_assert_get((uint64_t)id3, &got) == 0);
    assert(got.status == ASSERT_DISPUTED);
    assert(kg_assert_get((uint64_t)id4, &got) == 0);
    assert(got.status == ASSERT_RETRACTED);
    assert(strcmp(got.retraction_reason, "misidentified") == 0);
    assert(kg_dispute_count() == 1);
    Dispute disp;
    assert(kg_dispute_get(0, &disp) == 0);
    assert(disp.conflict_class == DISPUTE_FUNCTIONAL);
    assert(kg_dispute_get(1, &disp) == -1);

    /* next_id stays monotonic after reload: the next add gets a fresh id. */
    Assertion e = mk("ash", "is_a", "tree");
    int64_t id5 = kg_assert_add(&e);
    assert(id5 > id4);

    printf("[assertions] v2 round-trip: ids/confidences/statuses/premises/"
           "reason/dispute identical\n");
    kg_cleanup();
}

static void test_v1_migration(void) {
    char v1path[300], nohdrpath[300];
    snprintf(v1path, sizeof(v1path), "%s/kg-v1.dat", tmpdir);
    snprintf(nohdrpath, sizeof(nohdrpath), "%s/kg-nohdr.dat", tmpdir);

    /* v1 with header. */
    write_file(v1path,
               "# AGI-KG 1\n"
               "legacy\tsubject\tvalue\n"
               "fire\tcauses\tsmoke\n");
    assert(kg_init() == 0);
    assert(kg_load(v1path) == 1);
    Assertion got;
    Assertion out[4];
    assert(kg_assert_query_all("legacy", "subject", "value", -1, out, 4) == 1);
    assert(kg_assert_get(out[0].id, &got) == 0);
    assert(got.source_type == SRC_LEGACY);
    assert(got.category == ASSERT_TESTIMONIAL);
    assert(got.confidence == 0.5f);
    /* Owner decision 2026-12-10: all legacy imports enter as PROPOSED,
     * including v1-triple upgrades — no legacy format or historical
     * presence confers ACCEPTED. */
    assert(got.status == ASSERT_PROPOSED);
    assert(strcmp(got.source_id, "legacy") == 0);
    assert(kg_assert_query_all("fire", "causes", "smoke", -1, out, 4) == 1);
    kg_cleanup();

    /* v1 with no header at all. */
    write_file(nohdrpath, "plain\tformat\treadable\n");
    assert(kg_init() == 0);
    assert(kg_load(nohdrpath) == 1);
    assert(kg_assert_query_all("plain", "format", "readable", -1, out, 4) == 1);
    assert(kg_assert_get(out[0].id, &got) == 0);
    assert(got.source_type == SRC_LEGACY);

    /* The next save writes v2. */
    char v2path[300];
    snprintf(v2path, sizeof(v2path), "%s/kg-v1-resaved.dat", tmpdir);
    assert(kg_save(v2path) == 0);
    FILE *f = fopen(v2path, "r");
    assert(f != NULL);
    char header[64];
    assert(fgets(header, sizeof(header), f) != NULL);
    assert(strcmp(header, "# AGI-KG 2\n") == 0);
    assert(fclose(f) == 0);
    printf("[assertions] v1 migration: legacy provenance "
           "(SRC_LEGACY/TESTIMONIAL/0.5/PROPOSED), resave writes v2\n");
    kg_cleanup();
}

static void test_malformed_and_truncated(void) {
    char goodpath[300], badpath[300], truncpath[300];
    snprintf(goodpath, sizeof(goodpath), "%s/kg-good.dat", tmpdir);
    snprintf(badpath, sizeof(badpath), "%s/kg-bad.dat", tmpdir);
    snprintf(truncpath, sizeof(truncpath), "%s/kg-trunc.dat", tmpdir);

    /* Establish good state and save it. */
    assert(kg_init() == 0);
    Assertion a = mk("keep", "is_a", "fact");
    int64_t id = kg_assert_add(&a);
    assert(id > 0);
    assert(kg_save(goodpath) == 0);

    /* Malformed v1: a bad line fails the whole load with rollback. */
    write_file(badpath, "new\tpredicate\tvalue\nmalformed\n");
    assert(kg_load(badpath) == -1);
    Assertion got;
    assert(kg_assert_get((uint64_t)id, &got) == 0); /* pre-load state kept */
    assert(kg_assert_query_all("new", NULL, NULL, -1, &got, 1) == 0);

    /* Malformed v2: wrong column count fails with rollback. */
    write_file(badpath, "# AGI-KG 2\n1\tonly\ttwo\n");
    assert(kg_load(badpath) == -1);
    assert(kg_assert_get((uint64_t)id, &got) == 0);

    /* Truncated v2: last assertion line cut mid-field fails with rollback. */
    FILE *src = fopen(goodpath, "r");
    assert(src != NULL);
    char content[4096];
    size_t len = fread(content, 1, sizeof(content) - 1, src);
    assert(fclose(src) == 0);
    content[len] = '\0';
    /* Cut the final line in half (keep the header + a partial line). */
    char *last_nl = strrchr(content, '\n');
    assert(last_nl != NULL);
    *last_nl = '\0'; /* drop the trailing newline: last line now unterminated */
    /* Truncate inside the last line's fields. */
    size_t half = strlen(content) / 2;
    content[half] = '\0';
    write_file(truncpath, content);
    assert(kg_load(truncpath) == -1);
    assert(kg_assert_get((uint64_t)id, &got) == 0);

    /* The good snapshot still loads after all the failed loads. */
    kg_cleanup();
    assert(kg_load(goodpath) == 1);
    assert(kg_assert_get((uint64_t)id, &got) == 0);
    assert(strcmp(got.subject, "keep") == 0);

    /* Missing file is 0, not an error. */
    assert(kg_load("/tmp/agi-kg-asserts-does-not-exist-987654") == 0);
    assert(kg_assert_get((uint64_t)id, &got) == 0); /* state untouched */

    printf("[assertions] malformed v1/v2 + truncated v2 fail with rollback; "
           "good snapshot intact\n");
    kg_cleanup();
}

int main(void) {
    char tmpl[] = "/tmp/agi-kg-asserts-XXXXXX";
    assert(mkdtemp(tmpl) != NULL);
    strcpy(tmpdir, tmpl);

    test_add_get_query();
    test_status_transitions();
    test_supersede();
    test_duplicate_submission();
    test_invalid_input();
    test_truth_hardening();
    test_v2_round_trip();
    test_v1_migration();
    test_malformed_and_truncated();
    test_cap(); /* last: fills the store to the cap */

    char cmd[320];
    snprintf(cmd, sizeof(cmd), "rm -rf %s", tmpdir);
    assert(system(cmd) == 0);
    printf("test_knowledge_assertions: PASS\n");
    return 0;
}
