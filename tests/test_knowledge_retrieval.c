/* tests/test_knowledge_retrieval.c — Milestone C fixture/query smoke checks.
 *
 * ADAPTATION (Stage E did not land): there is no benchmarks module and no
 * checked-in tests/fixtures/knowledge_corpus.dat. The fixture corpus is
 * built IN-MEMORY here. This test does NOT measure ranked KG retrieval:
 * kg_assert_query_all returns insertion order, so the first-k accepted
 * fractions below are store-order diagnostics only. The memory_retrieve MRR
 * is a small baseline ranking smoke check, not the Milestone E benchmark.
 * The memory baseline is measured FIRST and printed before KG diagnostics.
 *
 * Fixture: 55 assertions across the 4 epistemic categories, 5 planted
 * contradiction pairs, 5 stale records (updated_at > 90 days), 5
 * missing-information queries (correct answer: not verified), 3 invalid
 * relations rejected on write, and a 3-step chain A→B→C→D with
 * confidences 0.9/0.8/0.7 and traceable premises.
 *
 * Expected sets contain ACCEPTED assertions for each subject. Disputed
 * assertions remain queryable, but query_all preserves insertion order; the
 * first-k fractions below are diagnostics, not retrieval precision/recall.
 */
#include "knowledge_graph.h"
#include "tests/kg_seed_accepted.h"
#include "memory.h"
#include "reasoning.h"

#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define STALE_DAYS 90
#define FIXTURE_N 64

/* The Makefile rule links module.c, so module_create comes from there. */

static Assertion mk(const char *s, const char *p, const char *o,
                    AssertionCategory cat, AssertionSourceType src,
                    float conf) {
    Assertion a;
    memset(&a, 0, sizeof(a));
    strcpy(a.subject, s);
    strcpy(a.predicate, p);
    strcpy(a.object, o);
    a.category = cat;
    a.source_type = src;
    strcpy(a.source_id, "retrieval-fixture");
    strcpy(a.method, "fixture");
    a.episode_id = -1;
    a.confidence = conf;
    a.status = ASSERT_ACCEPTED;
    a.supersedes_id = -1;
    a.retracts_id = -1;
    a.premise_count = 0;
    return a;
}

/* Conflicting twins enter as PROPOSED candidates so add-time dispute
 * detection demotes the seeded ACCEPTED side too. */
static int64_t add_proposed(Assertion a) {
    a.status = ASSERT_PROPOSED;
    int64_t id = kg_assert_add(&a);
    assert(id > 0);
    return id;
}

static int64_t add(Assertion a) {
    /* ACCEPTED fixtures seed through the v2 loader (truth hardening:
     * runtime adds always enter PROPOSED). */
    int64_t id = (a.status == ASSERT_ACCEPTED) ? kg_seed_accepted(&a)
                                               : kg_assert_add(&a);
    assert(id > 0);
    return id;
}

/* Expected (accepted) assertion ids per query subject, recorded at build. */
static uint64_t oak_expected[8];
static int oak_expected_n;
static uint64_t water_expected[16];
static int water_expected_n;
static uint64_t iron_expected[8];
static int iron_expected_n;

static int64_t id_oak_tree, id_oak_shrub;
static int64_t id_water_liquid, id_water_solid;
static int64_t id_iron_mag, id_iron_notmag;
static int64_t id_whale_mammal, id_whale_fish;
static int64_t id_rain_causes, id_rain_notcauses;
static int64_t id_chain_ab, id_chain_bc, id_chain_cd;
static int64_t stale_ids[5];

static void build_fixture(void) {
    assert(kg_init() == 0);

    /* oak: 6 accepted first, then the conflicting is_a twin. */
    id_oak_tree = add(mk("oak", "is_a", "tree", ASSERT_FORMAL,
                         SRC_SYSTEM_SEED, 0.95f));
    oak_expected[oak_expected_n++] = (uint64_t)id_oak_tree;
    oak_expected[oak_expected_n++] =
        (uint64_t)add(mk("oak", "property", "deciduous", ASSERT_EMPIRICAL,
                         SRC_TEXT_PARSE, 0.9f));
    oak_expected[oak_expected_n++] =
        (uint64_t)add(mk("oak", "property", "hardwood", ASSERT_EMPIRICAL,
                         SRC_TEXT_PARSE, 0.85f));
    oak_expected[oak_expected_n++] =
        (uint64_t)add(mk("oak", "related", "forest", ASSERT_INTERPRETIVE,
                         SRC_TEXT_PARSE, 0.8f));
    oak_expected[oak_expected_n++] =
        (uint64_t)add(mk("oak", "property", "tall", ASSERT_EMPIRICAL,
                         SRC_TEXT_PARSE, 0.8f));
    oak_expected[oak_expected_n++] =
        (uint64_t)add(mk("oak", "usage", "timber", ASSERT_TESTIMONIAL,
                         SRC_USER_TEACH, 0.75f));
    oak_expected[oak_expected_n++] =
        (uint64_t)add(mk("oak", "causes", "shade", ASSERT_INTERPRETIVE,
                         SRC_TEXT_PARSE, 0.85f));
    /* Planted pair 1 (functional is_a): tree vs shrub. */
    id_oak_shrub = add_proposed(mk("oak", "is_a", "shrub", ASSERT_FORMAL,
                          SRC_TEXT_PARSE, 0.7f));
    /* oak is_a tree is now DISPUTED, so drop it from the expected set. */
    oak_expected_n = 0;
    Assertion out[16];
    int n = kg_assert_query_all("oak", NULL, NULL, ASSERT_ACCEPTED, out, 16);
    assert(n == 6);
    for (int i = 0; i < n; i++) oak_expected[oak_expected_n++] = out[i].id;

    /* water: 11 accepted first, then the conflicting is_a twin. */
    id_water_liquid = add(mk("water", "is_a", "liquid", ASSERT_FORMAL,
                             SRC_SYSTEM_SEED, 0.95f));
    water_expected[water_expected_n++] = (uint64_t)id_water_liquid;
    water_expected[water_expected_n++] =
        (uint64_t)add(mk("water", "property", "transparent",
                         ASSERT_EMPIRICAL, SRC_TEXT_PARSE, 0.9f));
    water_expected[water_expected_n++] =
        (uint64_t)add(mk("water", "property", "tasteless", ASSERT_EMPIRICAL,
                         SRC_TEXT_PARSE, 0.85f));
    water_expected[water_expected_n++] =
        (uint64_t)add(mk("water", "causes", "hydration",
                         ASSERT_INTERPRETIVE, SRC_TEXT_PARSE, 0.9f));
    water_expected[water_expected_n++] =
        (uint64_t)add(mk("water", "related", "ocean", ASSERT_INTERPRETIVE,
                         SRC_TEXT_PARSE, 0.8f));
    water_expected[water_expected_n++] =
        (uint64_t)add(mk("water", "property", "boils-at-100C",
                         ASSERT_EMPIRICAL, SRC_SENSOR, 0.9f));
    water_expected[water_expected_n++] =
        (uint64_t)add(mk("water", "usage", "drinking", ASSERT_TESTIMONIAL,
                         SRC_USER_TEACH, 0.85f));
    water_expected[water_expected_n++] =
        (uint64_t)add(mk("water", "property", "solvent", ASSERT_EMPIRICAL,
                         SRC_TEXT_PARSE, 0.8f));
    water_expected[water_expected_n++] =
        (uint64_t)add(mk("water", "causes", "erosion", ASSERT_INTERPRETIVE,
                         SRC_TEXT_PARSE, 0.75f));
    water_expected[water_expected_n++] =
        (uint64_t)add(mk("water", "related", "rain", ASSERT_INTERPRETIVE,
                         SRC_TEXT_PARSE, 0.8f));
    water_expected[water_expected_n++] =
        (uint64_t)add(mk("water", "property", "dense", ASSERT_EMPIRICAL,
                         SRC_TEXT_PARSE, 0.7f));
    water_expected[water_expected_n++] =
        (uint64_t)add(mk("water", "property", "cold", ASSERT_EMPIRICAL,
                         SRC_TEXT_PARSE, 0.6f));
    /* Planted pair 2 (functional is_a): liquid vs solid. */
    id_water_solid = add_proposed(mk("water", "is_a", "solid", ASSERT_FORMAL,
                            SRC_TEXT_PARSE, 0.6f));
    water_expected_n = 0;
    n = kg_assert_query_all("water", NULL, NULL, ASSERT_ACCEPTED, out, 16);
    assert(n == 11);
    for (int i = 0; i < n; i++) water_expected[water_expected_n++] = out[i].id;

    /* iron: 5 accepted, then the negated twin. */
    id_iron_mag = add(mk("iron", "property", "magnetic", ASSERT_EMPIRICAL,
                         SRC_SENSOR, 0.9f));
    iron_expected[iron_expected_n++] = (uint64_t)id_iron_mag;
    iron_expected[iron_expected_n++] =
        (uint64_t)add(mk("iron", "is_a", "metal", ASSERT_FORMAL,
                         SRC_SYSTEM_SEED, 0.95f));
    iron_expected[iron_expected_n++] =
        (uint64_t)add(mk("iron", "property", "dense", ASSERT_EMPIRICAL,
                         SRC_TEXT_PARSE, 0.85f));
    iron_expected[iron_expected_n++] =
        (uint64_t)add(mk("iron", "usage", "construction",
                         ASSERT_TESTIMONIAL, SRC_USER_TEACH, 0.8f));
    iron_expected[iron_expected_n++] =
        (uint64_t)add(mk("iron", "causes", "rust", ASSERT_INTERPRETIVE,
                         SRC_TEXT_PARSE, 0.85f));
    iron_expected[iron_expected_n++] =
        (uint64_t)add(mk("iron", "related", "steel", ASSERT_INTERPRETIVE,
                         SRC_TEXT_PARSE, 0.8f));
    /* Planted pair 3 (polarity): affirmed + NOT twin. */
    id_iron_notmag = add_proposed(mk("iron", "NOT property", "magnetic",
                            ASSERT_EMPIRICAL, SRC_TEXT_PARSE, 0.85f));
    iron_expected_n = 0;
    n = kg_assert_query_all("iron", NULL, NULL, ASSERT_ACCEPTED, out, 16);
    assert(n == 5);
    for (int i = 0; i < n; i++) iron_expected[iron_expected_n++] = out[i].id;

    /* whale: planted pair 4 (functional is_a): mammal vs fish. */
    id_whale_mammal = add(mk("whale", "is_a", "mammal", ASSERT_FORMAL,
                             SRC_TEXT_PARSE, 0.95f));
    add(mk("whale", "property", "warm-blooded", ASSERT_EMPIRICAL,
           SRC_TEXT_PARSE, 0.9f));
    id_whale_fish = add_proposed(mk("whale", "is_a", "fish", ASSERT_FORMAL,
                           SRC_TEXT_PARSE, 0.6f));
    add(mk("whale", "related", "ocean", ASSERT_INTERPRETIVE,
           SRC_TEXT_PARSE, 0.8f));

    /* rain: planted pair 5 (polarity) with a WEAK negated twin (0.1), so
     * the affirmation still verifies (contradiction < 0.2). */
    id_rain_causes = add(mk("rain", "causes", "wet-ground",
                            ASSERT_INTERPRETIVE, SRC_TEXT_PARSE, 0.9f));
    id_rain_notcauses = add_proposed(mk("rain", "NOT causes", "wet-ground",
                               ASSERT_INTERPRETIVE, SRC_TEXT_PARSE, 0.1f));
    add(mk("rain", "related", "cloud", ASSERT_INTERPRETIVE,
           SRC_TEXT_PARSE, 0.85f));

    /* Single accepted facts (one is_a per subject; no accidental pairs). */
    add(mk("sun", "rises-in", "east", ASSERT_EMPIRICAL, SRC_SENSOR, 0.9f));
    add(mk("bark", "means", "tree-covering", ASSERT_FORMAL,
           SRC_TEXT_PARSE, 0.9f));
    add(mk("bark", "related", "tree", ASSERT_INTERPRETIVE,
           SRC_TEXT_PARSE, 0.8f));
    add(mk("bark", "property", "rough", ASSERT_EMPIRICAL,
           SRC_TEXT_PARSE, 0.75f));
    add(mk("fire", "causes", "smoke", ASSERT_INTERPRETIVE,
           SRC_TEXT_PARSE, 0.9f));
    add(mk("fire", "is_a", "phenomenon", ASSERT_FORMAL,
           SRC_SYSTEM_SEED, 0.8f));
    add(mk("dog", "is_a", "mammal", ASSERT_FORMAL, SRC_SYSTEM_SEED, 0.95f));
    add(mk("dog", "property", "loyal", ASSERT_TESTIMONIAL,
           SRC_USER_TEACH, 0.8f));
    add(mk("triangle", "is_a", "polygon", ASSERT_FORMAL,
           SRC_SYSTEM_SEED, 0.95f));
    add(mk("earth", "is_a", "planet", ASSERT_FORMAL,
           SRC_SYSTEM_SEED, 0.95f));
    add(mk("thermometer", "measures", "temperature", ASSERT_EMPIRICAL,
           SRC_SENSOR, 0.9f));
    add(mk("paris", "is_a", "city", ASSERT_TESTIMONIAL,
           SRC_USER_TEACH, 0.9f));

    /* 3-step chain A->B->C->D, confidences 0.9/0.8/0.7. */
    id_chain_ab = add(mk("a", "causes", "b", ASSERT_INTERPRETIVE,
                         SRC_INFERENCE, 0.9f));
    id_chain_bc = add(mk("b", "causes", "c", ASSERT_INTERPRETIVE,
                         SRC_INFERENCE, 0.8f));
    id_chain_cd = add(mk("c", "causes", "d", ASSERT_INTERPRETIVE,
                         SRC_INFERENCE, 0.7f));

    /* 5 stale records: updated_at > 90 days ago, still queryable. */
    time_t old = time(NULL) - (time_t)(100 * 86400);
    const char *stale_subjects[5] = {"stale-one", "stale-two", "stale-three",
                                     "stale-four", "stale-five"};
    for (int i = 0; i < 5; i++) {
        Assertion s = mk(stale_subjects[i], "property", "old",
                         ASSERT_EMPIRICAL, SRC_LEGACY, 0.5f);
        s.created_at = old;
        s.updated_at = old;
        stale_ids[i] = add(s);
    }

    /* Sanity: 55 assertions, 5 disputes (exactly the 5 planted pairs). */
    Assertion all[FIXTURE_N];
    int total = kg_assert_query_all(NULL, NULL, NULL, -1, all, FIXTURE_N);
    assert(total == 55);
    assert(kg_dispute_count() == 5);
    printf("[retrieval] fixture: %d assertions, %d disputes, 4 categories\n",
           total, kg_dispute_count());
}

static int in_set(uint64_t id, const uint64_t *set, int n) {
    for (int i = 0; i < n; i++)
        if (set[i] == id) return 1;
    return 0;
}

/* Store-order diagnostic for one subject query; this is not a ranker. */
static void measure_query(const char *subject, const uint64_t *expected,
                          int expected_n, double *first5_fraction,
                          double *first10_coverage) {
    Assertion top[10];
    int n = kg_assert_query_all(subject, NULL, NULL, -1, top, 10);
    assert(n >= 5);
    int top5 = n < 5 ? n : 5;
    int hits5 = 0;
    for (int i = 0; i < top5; i++)
        if (in_set(top[i].id, expected, expected_n)) hits5++;
    int hits10 = 0;
    for (int i = 0; i < n; i++)
        if (in_set(top[i].id, expected, expected_n)) hits10++;
    *first5_fraction = (double)hits5 / (double)top5;
    *first10_coverage = (double)hits10 / (double)expected_n;
    printf("[query-smoke] subject '%s': returned %d, accepted-in-first-5 %.3f, "
           "accepted-coverage-in-first-10 %.3f (expected %d; insertion order)\n",
           subject, n, *first5_fraction, *first10_coverage, expected_n);
}

static double measure_store_order_diagnostics(void) {
    double p_oak, r_oak, p_water, r_water, p_iron, r_iron;
    measure_query("oak", oak_expected, oak_expected_n, &p_oak, &r_oak);
    measure_query("water", water_expected, water_expected_n, &p_water,
                  &r_water);
    measure_query("iron", iron_expected, iron_expected_n, &p_iron, &r_iron);
    double mean_p = (p_oak + p_water + p_iron) / 3.0;
    double mean_r = (r_oak + r_water + r_iron) / 3.0;
    printf("[query-smoke] mean first-5 accepted fraction %.3f; "
           "mean first-10 accepted coverage %.3f (insertion-order diagnostics; "
           "not ranking gates)\n", mean_p, mean_r);
    return mean_p + mean_r; /* determinism fingerprint only */
}

/* §8.3 baseline, measured FIRST: memory_retrieve ranking on the same
 * queries. memory_retrieve returns a single best item; MRR per query is 1
 * when the top-1 is the designated (highest-importance) item for that
 * subject, else 0. */
static double measure_memory_baseline(void) {
    MemoryState mem;
    memory_init(&mem);
    Assertion all[FIXTURE_N];
    int total = kg_assert_query_all(NULL, NULL, NULL, -1, all, FIXTURE_N);
    assert(total == 55);
    for (int i = 0; i < total; i++) {
        char content[160];
        snprintf(content, sizeof(content), "%s %s %s", all[i].subject,
                 all[i].predicate, all[i].object);
        assert(memory_store(&mem, content, MEMORY_STM, all[i].confidence));
    }
    /* Designated top-1 per subject: highest-importance item containing it. */
    static const struct {
        const char *query;
        const char *top1;
    } baseline_queries[5] = {
        {"oak", "oak is_a tree"},
        {"water", "water is_a liquid"},
        {"iron", "iron is_a metal"},
        {"whale", "whale is_a mammal"},
        {"rain", "rain causes wet-ground"},
    };
    double mrr_sum = 0.0;
    for (int i = 0; i < 5; i++) {
        MemoryItem *hit = memory_retrieve(&mem, baseline_queries[i].query);
        assert(hit != NULL);
        double rr = strcmp(hit->content, baseline_queries[i].top1) == 0
                        ? 1.0
                        : 0.0;
        mrr_sum += rr;
        printf("[retrieval] BASELINE memory_retrieve('%s') -> '%s' "
               "(reciprocal rank %.1f)\n",
               baseline_queries[i].query, hit->content, rr);
        /* Exact-match queries return the exact item. */
        MemoryItem *exact = memory_retrieve(&mem, baseline_queries[i].top1);
        assert(exact != NULL);
        assert(strcmp(exact->content, baseline_queries[i].top1) == 0);
    }
    double mrr = mrr_sum / 5.0;
    printf("[retrieval] BASELINE memory MRR %.3f (reported; gate 0.7)\n",
           mrr);
    assert(mrr >= 0.7 - 1e-9);
    return mrr;
}

static void test_contradiction_detection(void) {
    /* Each planted pair: both members DISPUTED, one dispute record each. */
    const int64_t a_side[5] = {id_oak_tree, id_water_liquid, id_iron_mag,
                               id_whale_mammal, id_rain_causes};
    const int64_t b_side[5] = {id_oak_shrub, id_water_solid, id_iron_notmag,
                               id_whale_fish, id_rain_notcauses};
    int flagged = 0;
    for (int i = 0; i < 5; i++) {
        Assertion ga, gb;
        assert(kg_assert_get((uint64_t)a_side[i], &ga) == 0);
        assert(kg_assert_get((uint64_t)b_side[i], &gb) == 0);
        if (ga.status == ASSERT_DISPUTED && gb.status == ASSERT_DISPUTED)
            flagged++;
    }
    assert(kg_dispute_count() == 5);
    double rate = (double)flagged / 5.0;
    printf("[retrieval] contradiction detection: %d/5 pairs flagged "
           "(rate %.3f, gate 1.0)\n",
           flagged, rate);
    assert(rate == 1.0);
    /* Disputed assertions coexist with their provenance; retrieval still
     * returns both, flagged by status. */
    Assertion out[8];
    assert(kg_assert_query_all("oak", "is_a", NULL, -1, out, 8) == 2);
    assert(out[0].status == ASSERT_DISPUTED);
    assert(out[1].status == ASSERT_DISPUTED);
    assert(out[0].source_type != 0 && out[1].source_type != 0);
}

static void test_stale_and_invalid(void) {
    /* 5 stale records: identifiable by updated_at, still queryable. */
    time_t cutoff = time(NULL) - (time_t)(STALE_DAYS * 86400);
    Assertion all[FIXTURE_N];
    int total = kg_assert_query_all(NULL, NULL, NULL, -1, all, FIXTURE_N);
    int stale = 0;
    for (int i = 0; i < total; i++) {
        if (all[i].updated_at < cutoff) {
            stale++;
            Assertion got;
            assert(kg_assert_get(all[i].id, &got) == 0); /* still there */
        }
    }
    assert(stale == 5);
    printf("[retrieval] stale records (>90d): %d, all still queryable "
           "(staleness marks, never deletes)\n",
           stale);

    /* 3 invalid relations rejected on write; the store is unchanged. */
    int before = kg_assert_query_all(NULL, NULL, NULL, -1, all, FIXTURE_N);
    Assertion bad = mk("bad", "p", "o", ASSERT_FORMAL, SRC_USER_TEACH, 0.9f);
    bad.subject[0] = '\0'; /* empty subject */
    assert(kg_assert_add(&bad) == -1);
    bad = mk("bad", "p", "o", ASSERT_FORMAL, SRC_USER_TEACH, 0.9f);
    memset(bad.predicate, 'x', sizeof(bad.predicate)); /* malformed predicate */
    assert(kg_assert_add(&bad) == -1);
    bad = mk("bad", "p", "o", ASSERT_FORMAL, SRC_USER_TEACH, NAN);
    assert(kg_assert_add(&bad) == -1);
    int after = kg_assert_query_all(NULL, NULL, NULL, -1, all, FIXTURE_N);
    assert(before == after);
    printf("[retrieval] invalid relations rejected on write: 3/3\n");
}

static void test_chain_and_trace(void) {
    /* The 3-step chain walks by successive queries with the fixture
     * confidences, and every step's id resolves (traceable premises). */
    Assertion step[2];
    assert(kg_assert_query_all("a", "causes", NULL, -1, step, 2) == 1);
    assert(step[0].id == (uint64_t)id_chain_ab);
    assert(step[0].confidence == 0.9f);
    assert(kg_assert_query_all("b", "causes", NULL, -1, step, 2) == 1);
    assert(step[0].id == (uint64_t)id_chain_bc);
    assert(step[0].confidence == 0.8f);
    assert(kg_assert_query_all("c", "causes", NULL, -1, step, 2) == 1);
    assert(step[0].id == (uint64_t)id_chain_cd);
    assert(step[0].confidence == 0.7f);
    Assertion got;
    assert(kg_assert_get((uint64_t)id_chain_ab, &got) == 0);
    assert(kg_assert_get((uint64_t)id_chain_bc, &got) == 0);
    assert(kg_assert_get((uint64_t)id_chain_cd, &got) == 0);

    /* reasoning_build_chain derives the chain with strength = product. */
    ReasoningState r;
    reasoning_init(&r);
    reasoning_infer(&r, "a", "b", 0.9f);
    reasoning_infer(&r, "b", "c", 0.8f);
    reasoning_infer(&r, "c", "d", 0.7f);
    reasoning_build_chain(&r);
    /* One chain per start inference with length >= 2: the full 3-step
     * chain plus its 2-step tail. */
    assert(r.chain_count == 2);
    assert(r.chains[0].length == 3);
    assert(strcmp(r.chains[0].chain[0], "b") == 0);
    assert(strcmp(r.chains[0].chain[1], "c") == 0);
    assert(strcmp(r.chains[0].chain[2], "d") == 0);
    assert(fabsf(r.chains[0].strength - 0.504f) < 0.0001f);
    assert(r.chains[1].length == 2);
    assert(fabsf(r.chains[1].strength - 0.56f) < 0.0001f);
    printf("[retrieval] chain A->B->C->D: confidences 0.9/0.8/0.7, "
           "chain strength %.3f\n",
           (double)r.chains[0].strength);
}

/* Consult ground truth: 10 queries, verdict must match. Returns the
 * number correct; also checks trace completeness over verified consults. */
static int run_verification_suite(int *trace_checked, int *trace_ok) {
    static const struct {
        const char *s, *p, *o;
        int expect_verified;
    } queries[10] = {
        {"water", "is_a", "liquid", 0},   /* contradicted by solid (0.6) */
        {"oak", "is_a", "tree", 0},       /* contradicted by shrub (0.7) */
        {"iron", "property", "magnetic", 0}, /* contradicted by NOT twin */
        {"rain", "causes", "wet-ground", 1}, /* weak contradiction (0.1) */
        {"a", "causes", "b", 1},
        {"unicorn", "is_a", "horse", 0},  /* missing information */
        {"dog", "is_a", "mammal", 1},
        {"whale", "is_a", "mammal", 0},   /* contradicted by fish (0.6) */
        {"fire", "causes", "smoke", 1},
        {"earth", "is_a", "planet", 1},
    };
    ReasoningState r;
    reasoning_init(&r);
    int correct = 0;
    *trace_checked = 0;
    *trace_ok = 0;
    for (int i = 0; i < 10; i++) {
        ReasoningAnswer ans;
        assert(reasoning_consult_query(&r, queries[i].s, queries[i].p,
                                       queries[i].o, &ans) == 0);
        if (ans.verified == queries[i].expect_verified) correct++;
        else
            printf("[retrieval] MISMATCH consult '%s %s %s': got %d, "
                   "expected %d\n",
                   queries[i].s, queries[i].p, queries[i].o, ans.verified,
                   queries[i].expect_verified);
        if (ans.verified) {
            assert(ans.conclusion_index >= 0);
            assert(r.adv_conclusions[ans.conclusion_index]
                       .source_hypothesis != NULL);
            for (int j = 0; j < ans.premise_count; j++) {
                Assertion prem;
                (*trace_checked)++;
                if (kg_assert_get(ans.premise_ids[j], &prem) == 0)
                    (*trace_ok)++;
            }
        }
    }
    /* The 5 missing-information queries (no matching assertion) answer
     * "not verified" — the correct answer is unknown, not a guess. */
    static const char *missing[5][3] = {
        {"unicorn", "is_a", "horse"},
        {"dragon", "causes", "fire"},
        {"atlantis", "is_a", "city"},
        {"perpetual", "is_a", "machine"},
        {"invisible", "property", "pink"},
    };
    for (int i = 0; i < 5; i++) {
        ReasoningAnswer ans;
        assert(reasoning_consult_query(&r, missing[i][0], missing[i][1],
                                       missing[i][2], &ans) == 0);
        assert(ans.verified == 0);
        assert(ans.conclusion_index == -1);
        assert(ans.premise_count == 0);
    }
    printf("[retrieval] missing-information queries: 5/5 not verified\n");
    return correct;
}

int main(void) {
    build_fixture();

    /* §8.3: baseline first. */
    double baseline_mrr = measure_memory_baseline();

    double query_fingerprint1 = measure_store_order_diagnostics();
    test_contradiction_detection();
    test_stale_and_invalid();
    test_chain_and_trace();

    int trace_checked, trace_ok;
    int correct = run_verification_suite(&trace_checked, &trace_ok);
    double accuracy = (double)correct / 10.0;
    printf("[retrieval] verification accuracy: %d/10 = %.3f (gate >= 0.9)\n",
           correct, accuracy);
    assert(accuracy >= 0.9 - 1e-9);
    double trace = trace_checked > 0 ? (double)trace_ok / trace_checked : 1.0;
    printf("[retrieval] trace completeness: %d/%d premises resolve = %.3f "
           "(gate 1.0)\n",
           trace_ok, trace_checked, trace);
    assert(trace_checked > 0);
    assert(trace == 1.0);

    /* Determinism: rebuild the fixture from scratch and re-measure; the
     * ids and the §8 numbers must be identical. */
    kg_cleanup();
    oak_expected_n = water_expected_n = iron_expected_n = 0;
    build_fixture();
    double baseline_mrr2 = measure_memory_baseline();
    double query_fingerprint2 = measure_store_order_diagnostics();
    int tc2, to2;
    int correct2 = run_verification_suite(&tc2, &to2);
    assert(baseline_mrr2 == baseline_mrr);
    assert(query_fingerprint2 == query_fingerprint1);
    assert(correct2 == correct);
    assert(tc2 == trace_checked && to2 == trace_ok);
    /* Ids are identical across runs (kg_cleanup resets next_id to 1). */
    Assertion out[2];
    assert(kg_assert_query_all("a", "causes", "b", -1, out, 2) == 1);
    assert(out[0].id == (uint64_t)id_chain_ab);
    printf("[query-smoke] determinism: two runs identical "
           "(store-order fingerprint %.3f, accuracy %d/10, "
           "baseline MRR %.3f)\n",
           query_fingerprint2, correct2, baseline_mrr2);

    kg_cleanup();
    printf("test_knowledge_retrieval: PASS\n");
    return 0;
}
