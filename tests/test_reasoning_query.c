/* tests/test_reasoning_query.c — reasoning_consult_query (Milestone C,
 * design §7.2, §11.1).
 *
 * Covers: supporting evidence assembled, contradicting evidence attached
 * (supports=-1), verify verdict matches fixture ground truth, verified ->
 * AdvancedConclusion with source_hypothesis set, premise ids resolve via
 * kg_assert_get. Negatives: no matching assertions -> not verified, no
 * conclusion; only contradicting evidence -> not verified.
 */
#include "knowledge_graph.h"
#include "tests/kg_seed_accepted.h"
#include "reasoning.h"

#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

/* reasoning_module() needs this contract symbol; the unit test exercises
 * the state-level API and deliberately does not initialize a runtime
 * module. */
void module_create(Module *module, const char *name, void *state,
                   ModuleInit init, ModuleRun run, ModuleCleanup cleanup) {
    (void)module;
    (void)name;
    (void)state;
    (void)init;
    (void)run;
    (void)cleanup;
}

static Assertion mk(const char *s, const char *p, const char *o, float conf) {
    Assertion a;
    memset(&a, 0, sizeof(a));
    strcpy(a.subject, s);
    strcpy(a.predicate, p);
    strcpy(a.object, o);
    a.category = ASSERT_INTERPRETIVE;
    a.source_type = SRC_TEXT_PARSE;
    strcpy(a.source_id, "reasoning-fixture");
    strcpy(a.method, "fixture");
    a.episode_id = -1;
    a.confidence = conf;
    a.status = ASSERT_ACCEPTED;
    a.supersedes_id = -1;
    a.retracts_id = -1;
    a.premise_count = 0;
    return a;
}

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

static void test_verified_consult(void) {
    assert(kg_init() == 0);
    ReasoningState r;
    reasoning_init(&r);

    /* Clean supporting case: one assertion, confidence 0.95, no conflict. */
    int64_t dog_id = add(mk("dog", "is_a", "mammal", 0.95f));

    ReasoningAnswer ans;
    assert(reasoning_consult_query(&r, "dog", "is_a", "mammal", &ans) == 0);
    assert(ans.verified == 1);
    assert(ans.conclusion_index >= 0);
    assert(fabsf(ans.support - 0.95f) < 0.0001f);
    assert(ans.contradiction == 0.0f);
    assert(ans.premise_count == 1);
    assert(ans.premise_ids[0] == (uint64_t)dog_id);

    /* The conclusion is recorded with its source hypothesis set. */
    const AdvancedConclusion *concl =
        &r.adv_conclusions[ans.conclusion_index];
    assert(concl->source_hypothesis != NULL);
    assert(strcmp(concl->statement, "dog is_a mammal") == 0);
    assert(concl->source_hypothesis == &r.hypotheses[0]);
    assert(r.hypotheses[0].verified);
    assert(r.hypotheses[0].support_count == 1);
    assert(r.hypotheses[0].contradiction_count == 0);

    /* Every premise id resolves to a stored assertion. */
    Assertion prem;
    assert(kg_assert_get(ans.premise_ids[0], &prem) == 0);
    assert(strcmp(prem.subject, "dog") == 0);
    assert(prem.confidence == 0.95f);

    printf("[reasoning-query] verified consult: support %.2f, conclusion "
           "idx %d, source_hypothesis set, premise resolves\n",
           (double)ans.support, ans.conclusion_index);
    kg_cleanup();
}

static void test_functional_contradiction(void) {
    assert(kg_init() == 0);
    ReasoningState r;
    reasoning_init(&r);

    /* Functional conflict: oak is_a tree (0.95) vs oak is_a shrub (0.7).
     * Both become DISPUTED at add time. Neither is positive evidence; the
     * disputed records are represented only in the contradiction channel. */
    int64_t tree_id = add(mk("oak", "is_a", "tree", 0.95f));
    int64_t shrub_id = add_proposed(mk("oak", "is_a", "shrub", 0.7f));
    assert(kg_dispute_count() == 1);

    int before = r.hypothesis_count;
    ReasoningAnswer ans;
    assert(reasoning_consult_query(&r, "oak", "is_a", "tree", &ans) == 0);
    assert(ans.verified == 0);
    assert(ans.conclusion_index == -1);
    assert(ans.support == 0.0f);
    assert(fabsf(ans.contradiction - 0.95f) < 0.0001f);
    assert(ans.premise_count == 0);
    (void)tree_id;

    /* The hypothesis itself records the contradicting evidence. */
    const ReasoningHypothesis *h = &r.hypotheses[before];
    assert(h->support_count == 0);
    assert(h->contradiction_count == 1);
    assert(!h->verified);
    /* The contradicting premise is a real stored assertion. */
    Assertion prem;
    assert(kg_assert_get((uint64_t)shrub_id, &prem) == 0);
    assert(prem.status == ASSERT_DISPUTED);

    /* The twin claim does not verify either (support 0.7 < 0.8). */
    assert(reasoning_consult_query(&r, "oak", "is_a", "shrub", &ans) == 0);
    assert(ans.verified == 0);
    assert(ans.conclusion_index == -1);

    printf("[reasoning-query] functional contradiction: support %.2f vs "
           "contradiction %.2f -> not verified, no conclusion\n",
           0.95, 0.7);
    kg_cleanup();
}

static void test_polarity_contradiction(void) {
    assert(kg_init() == 0);
    ReasoningState r;
    reasoning_init(&r);

    /* Contract A (conservative disputed-pair contract): a polarity
     * conflict disputes BOTH records at add time, and the consult
     * counts only ACCEPTED assertions as support. A disputed claim
     * therefore has support 0.0 and cannot verify; the conflict is
     * reported in the contradiction channel, strongest record per
     * source (both twins share source "reasoning-fixture"). */
    int64_t iron_id = add(mk("iron", "property", "magnetic", 0.9f));
    int64_t iron_not_id = add_proposed(mk("iron", "NOT property", "magnetic", 0.85f));
    Assertion prem;
    assert(kg_assert_get((uint64_t)iron_id, &prem) == 0);
    assert(prem.status == ASSERT_DISPUTED);
    assert(kg_assert_get((uint64_t)iron_not_id, &prem) == 0);
    assert(prem.status == ASSERT_DISPUTED);
    ReasoningAnswer ans;
    assert(reasoning_consult_query(&r, "iron", "property", "magnetic",
                                   &ans) == 0);
    assert(ans.verified == 0);
    assert(ans.conclusion_index == -1);
    assert(ans.support == 0.0f);
    assert(fabsf(ans.contradiction - 0.9f) < 0.0001f);
    assert(ans.premise_count == 0);

    /* Weak polarity twin (0.1): same lifecycle — both records are
     * DISPUTED, so the claim still cannot verify. The contradiction
     * aggregate is 0.9, not 0.1: best-per-source keeps the strongest
     * record of the shared source across the combined contradiction
     * array (reasoning.c: assertion_is_best_for_source). */
    int64_t rain_id = add(mk("rain", "causes", "wet-ground", 0.9f));
    int64_t rain_not_id = add_proposed(mk("rain", "NOT causes", "wet-ground", 0.1f));
    assert(kg_assert_get((uint64_t)rain_id, &prem) == 0);
    assert(prem.status == ASSERT_DISPUTED);
    assert(kg_assert_get((uint64_t)rain_not_id, &prem) == 0);
    assert(prem.status == ASSERT_DISPUTED);
    assert(reasoning_consult_query(&r, "rain", "causes", "wet-ground",
                                   &ans) == 0);
    assert(ans.verified == 0);
    assert(ans.conclusion_index == -1);
    assert(ans.support == 0.0f);
    assert(fabsf(ans.contradiction - 0.9f) < 0.0001f);
    assert(ans.premise_count == 0);

    printf("[reasoning-query] polarity: disputed pair cannot verify "
           "(support 0.0, contradiction 0.9)\n");
    kg_cleanup();
}

static void test_repeated_source_is_not_independent(void) {
    assert(kg_init() == 0);
    ReasoningState r;
    reasoning_init(&r);

    /* Repeated identical submissions remain in the audit history, but
     * one source contributes only its strongest confidence once. */
    Assertion first = mk("water", "boils_at", "100C", 0.4f);
    strcpy(first.source_id, "source-a");
    add(first);
    Assertion repeat = mk("water", "boils_at", "100C", 0.5f);
    strcpy(repeat.source_id, "source-a");
    add(repeat);

    ReasoningAnswer ans;
    assert(reasoning_consult_query(&r, "water", "boils_at", "100C", &ans) == 0);
    assert(ans.verified == 0);
    assert(ans.conclusion_index == -1);
    assert(fabsf(ans.support - 0.5f) < 0.0001f);
    assert(ans.premise_count == 1);

    /* A genuinely independent source can add corroboration. */
    Assertion independent = mk("water", "boils_at", "100C", 0.3f);
    strcpy(independent.source_id, "source-b");
    add(independent);
    assert(reasoning_consult_query(&r, "water", "boils_at", "100C", &ans) == 0);
    assert(ans.verified == 1);
    assert(fabsf(ans.support - 0.8f) < 0.0001f);
    assert(ans.premise_count == 2);

    printf("[reasoning-query] repeated source counted once; independent source corroborates\n");
    kg_cleanup();
}

static void test_unaccepted_assertions_never_verify(void) {
    ReasoningState r;
    ReasoningAnswer ans;

    /* A proposed assertion is not evidence, even at maximum confidence. */
    assert(kg_init() == 0);
    reasoning_init(&r);
    Assertion proposed = mk("bird", "is_a", "animal", 1.0f);
    proposed.status = ASSERT_PROPOSED;
    add(proposed);
    assert(reasoning_consult_query(&r, "bird", "is_a", "animal", &ans) == 0);
    assert(ans.verified == 0);
    assert(ans.support == 0.0f);
    assert(ans.contradiction == 0.0f);
    assert(ans.premise_count == 0);
    assert(ans.conclusion_index == -1);
    kg_cleanup();

    /* A disputed assertion is conflict information, not positive support. */
    assert(kg_init() == 0);
    reasoning_init(&r);
    /* DISPUTED is reached by a real conflict: seeded ACCEPTED mammal
     * vs PROPOSED fish candidate disputes both. */
    add(mk("whale", "is_a", "mammal", 1.0f));
    add_proposed(mk("whale", "is_a", "fish", 1.0f));
    assert(reasoning_consult_query(&r, "whale", "is_a", "fish", &ans) == 0);
    assert(ans.verified == 0);
    assert(ans.support == 0.0f);
    assert(fabsf(ans.contradiction - 1.0f) < 0.0001f);
    assert(ans.premise_count == 0);
    assert(ans.conclusion_index == -1);
    kg_cleanup();
}

static void test_consult_survives_repeated_queries(void) {
    assert(kg_init() == 0);
    ReasoningState r;
    reasoning_init(&r);

    /* Finding (9): 20 distinct claims, each backed by one ACCEPTED
     * assertion at 0.95. Every consult must verify, even past the
     * 16-hypothesis and 8-conclusion caps: the adds evict the oldest
     * entries instead of failing. */
    char subject[32];
    for (int i = 0; i < 20; i++) {
        snprintf(subject, sizeof(subject), "item%d", i);
        add(mk(subject, "is_a", "thing", 0.95f));
    }
    ReasoningAnswer ans;
    for (int i = 0; i < 20; i++) {
        snprintf(subject, sizeof(subject), "item%d", i);
        assert(reasoning_consult_query(&r, subject, "is_a", "thing", &ans) == 0);
        assert(ans.verified == 1);
        assert(ans.conclusion_index >= 0);
        assert(ans.premise_count == 1);
    }
    /* Bounded retention: the arrays never exceed their caps, and the
     * saturated ones hold exactly the cap (oldest evicted, not leaked). */
    assert(r.hypothesis_count == MAX_HYPOTHESES);
    assert(r.adv_conclusion_count == MAX_ADVANCED_CONCLUSIONS);
    assert(r.evidence_count == 20);

    printf("[reasoning-query] 20 sequential consults: all verified, "
           "conclusion recorded, arrays bounded\n");
    kg_cleanup();
}

static void test_overlong_claim_is_rejected(void) {
    assert(kg_init() == 0);
    ReasoningState r;
    reasoning_init(&r);
    char subject[32], predicate[20], object[32];
    memset(subject, 's', sizeof(subject) - 1);
    subject[sizeof(subject) - 1] = '\0';
    memset(predicate, 'p', sizeof(predicate) - 1);
    predicate[sizeof(predicate) - 1] = '\0';
    memset(object, 'o', sizeof(object) - 1);
    object[sizeof(object) - 1] = '\0';

    char claim[128];
    snprintf(claim, sizeof(claim), "%s %s %s", subject, predicate, object);
    assert(reasoning_add_hypothesis(&r, claim, 0.5f) == -1);
    ReasoningAnswer ans;
    assert(reasoning_consult_query(&r, subject, predicate, object, &ans) == -1);
    assert(r.hypothesis_count == 0);
    assert(r.adv_conclusion_count == 0);
    kg_cleanup();
    printf("[reasoning-query] overlong combined claim rejected without truncation\n");
}

static void test_negatives(void) {
    assert(kg_init() == 0);
    ReasoningState r;
    reasoning_init(&r);

    /* No matching assertions -> not verified, no conclusion, no premises. */
    ReasoningAnswer ans;
    assert(reasoning_consult_query(&r, "unicorn", "is_a", "horse", &ans) ==
           0);
    assert(ans.verified == 0);
    assert(ans.conclusion_index == -1);
    assert(ans.premise_count == 0);
    assert(ans.support == 0.0f);
    assert(ans.contradiction == 0.0f);
    assert(r.adv_conclusion_count == 0);

    /* Only contradicting evidence: a negated twin with no affirmative
     * assertion. Support is 0, so verify requires support_count > 0 and
     * the claim is not verified. */
    add(mk("sun", "NOT rises-in", "east", 0.9f));
    assert(reasoning_consult_query(&r, "sun", "rises-in", "east", &ans) ==
           0);
    assert(ans.verified == 0);
    assert(ans.conclusion_index == -1);
    assert(ans.premise_count == 0);
    assert(ans.support == 0.0f);
    assert(fabsf(ans.contradiction - 0.9f) < 0.0001f);
    assert(r.adv_conclusion_count == 0);

    /* A retracted assertion does not support a claim: retract the only
     * evidence and the consult stops verifying. */
    int64_t fire_id = add(mk("fire", "causes", "smoke", 0.9f));
    assert(reasoning_consult_query(&r, "fire", "causes", "smoke", &ans) ==
           0);
    assert(ans.verified == 1);
    assert(kg_assert_retract((uint64_t)fire_id, "test retraction") == 0);
    assert(reasoning_consult_query(&r, "fire", "causes", "smoke", &ans) ==
           0);
    assert(ans.verified == 0);
    assert(ans.conclusion_index == -1);
    assert(ans.premise_count == 0);

    /* Bad input is rejected without touching reasoning state. */
    int hyps_before = r.hypothesis_count;
    assert(reasoning_consult_query(NULL, "a", "b", "c", &ans) == -1);
    assert(reasoning_consult_query(&r, NULL, "b", "c", &ans) == -1);
    assert(reasoning_consult_query(&r, "a", NULL, "c", &ans) == -1);
    assert(reasoning_consult_query(&r, "a", "b", NULL, &ans) == -1);
    assert(reasoning_consult_query(&r, "", "b", "c", &ans) == -1);
    assert(reasoning_consult_query(&r, "a", "b", "", &ans) == -1);
    assert(reasoning_consult_query(&r, "a", "b", "c", NULL) == -1);
    char long_subject[80];
    memset(long_subject, 'x', sizeof(long_subject) - 1);
    long_subject[sizeof(long_subject) - 1] = '\0';
    assert(reasoning_consult_query(&r, long_subject, "b", "c", &ans) == -1);
    assert(r.hypothesis_count == hyps_before);

    printf("[reasoning-query] negatives: no match / only-contradiction / "
           "retracted-evidence all not verified; bad input rejected\n");
    kg_cleanup();
}

static void test_chain_multihop_provenance(void) {
    assert(kg_init() == 0);
    ReasoningState r;
    reasoning_init(&r);
    int64_t a = add(mk("dog", "is_a", "mammal", 0.95f));
    int64_t b = add(mk("mammal", "is_a", "animal", 0.95f));
    ReasoningChainAnswer ans;
    assert(reasoning_consult_chain(&r, "dog", "is_a", "animal", 8, &ans) == 0);
    assert(ans.found == 1 && ans.abstained == 0 && ans.hop_count == 2);
    assert(ans.premise_ids[0] == (uint64_t)a);
    assert(ans.premise_ids[1] == (uint64_t)b);
    assert(strcmp(ans.nodes[0], "dog") == 0);
    assert(strcmp(ans.nodes[1], "mammal") == 0);
    assert(strcmp(ans.nodes[2], "animal") == 0);
    /* 0.95*0.95*0.9 = 0.81225 >= 0.8 threshold: verified, conclusion. */
    assert(fabsf(ans.strength - 0.81225f) < 0.0001f);
    assert(ans.verified == 1 && ans.conclusion_index >= 0);
    assert(strcmp(r.adv_conclusions[ans.conclusion_index].statement,
                  "dog is_a animal") == 0);
    /* Chain is one evidence item, not summed corroboration. */
    assert(r.evidence_count == 1);
    /* Store untouched: no derived assertion written, statuses same. */
    Assertion prem;
    assert(kg_assert_get((uint64_t)a, &prem) == 0);
    assert(prem.status == ASSERT_ACCEPTED);
    printf("[reasoning-chain] 2-hop provenance + strength verified\n");
    kg_cleanup();
}

static void test_chain_abstains(void) {
    assert(kg_init() == 0);
    ReasoningState r;
    reasoning_init(&r);
    add(mk("dog", "is_a", "mammal", 0.95f));
    Assertion proposed = mk("mammal", "is_a", "animal", 1.0f);
    proposed.status = ASSERT_PROPOSED;
    int64_t pid = add(proposed);
    ReasoningChainAnswer ans;
    int hyps = r.hypothesis_count, ev = r.evidence_count;
    /* PROPOSED middle hop breaks the chain: abstain, state untouched,
     * proposed assertion not promoted. */
    assert(reasoning_consult_chain(&r, "dog", "is_a", "animal", 8, &ans) == 0);
    assert(ans.found == 0 && ans.abstained == 1 && ans.hop_count == 0);
    assert(ans.verified == 0 && ans.conclusion_index == -1);
    assert(r.hypothesis_count == hyps && r.evidence_count == ev);
    Assertion prem;
    assert(kg_assert_get((uint64_t)pid, &prem) == 0);
    assert(prem.status == ASSERT_PROPOSED);
    /* Non-transitive predicate and self-chain abstain. */
    add(mk("dog", "likes", "mammal", 0.95f));
    add(mk("mammal", "likes", "animal", 0.95f));
    assert(reasoning_consult_chain(&r, "dog", "likes", "animal", 8, &ans) == 0);
    assert(ans.abstained == 1 && ans.found == 0);
    assert(reasoning_consult_chain(&r, "dog", "is_a", "dog", 8, &ans) == 0);
    assert(ans.abstained == 1);
    /* max_hops bound: 2-hop chain refused at max_hops=1. */
    add(mk("cat", "is_a", "feline", 0.95f));
    add(mk("feline", "is_a", "vertebrate", 0.95f));
    assert(reasoning_consult_chain(&r, "cat", "is_a", "vertebrate", 1, &ans) == 0);
    assert(ans.abstained == 1);
    assert(reasoning_consult_chain(&r, "cat", "is_a", "vertebrate", 2, &ans) == 0);
    assert(ans.found == 1 && ans.hop_count == 2);
    /* Bad input. */
    assert(reasoning_consult_chain(&r, "cat", "is_a", "vertebrate", 0, &ans) == -1);
    assert(reasoning_consult_chain(&r, "cat", "is_a", "vertebrate", 9, &ans) == -1);
    assert(reasoning_consult_chain(NULL, "cat", "is_a", "vertebrate", 2, &ans) == -1);
    printf("[reasoning-chain] proposed/non-transitive/bound abstentions\n");
    kg_cleanup();
}

static void test_chain_weak_and_contested(void) {
    assert(kg_init() == 0);
    ReasoningState r;
    reasoning_init(&r);
    /* Weak 3-hop chain: found with provenance, not verified. */
    add(mk("a1", "causes", "b1", 0.9f));
    add(mk("b1", "causes", "c1", 0.9f));
    add(mk("c1", "causes", "d1", 0.9f));
    ReasoningChainAnswer ans;
    assert(reasoning_consult_chain(&r, "a1", "causes", "d1", 8, &ans) == 0);
    assert(ans.found == 1 && ans.hop_count == 3);
    assert(fabsf(ans.strength - 0.59049f) < 0.0001f); /* .9^3*.9^2 */
    assert(ans.verified == 0 && ans.conclusion_index == -1);
    /* Contested hop: negated twin disputes the pair at add time,
     * so no ACCEPTED hop remains and the chain abstains. */
    add(mk("x1", "is_a", "y1", 0.95f));
    add(mk("y1", "is_a", "z1", 0.95f));
    add(mk("y1", "NOT is_a", "z1", 0.9f));
    assert(reasoning_consult_chain(&r, "x1", "is_a", "z1", 8, &ans) == 0);
    assert(ans.abstained == 1 && ans.found == 0);
    /* Cycle does not loop or fabricate: p->q->p, target absent. */
    add(mk("p1", "is_a", "q1", 0.95f));
    add(mk("q1", "is_a", "p1", 0.95f));
    assert(reasoning_consult_chain(&r, "p1", "is_a", "absent", 8, &ans) == 0);
    assert(ans.abstained == 1);
    printf("[reasoning-chain] weak found-unverified; contested/cycle abstain\n");
    kg_cleanup();
}

int main(void) {
    test_verified_consult();
    test_functional_contradiction();
    test_polarity_contradiction();
    test_repeated_source_is_not_independent();
    test_unaccepted_assertions_never_verify();
    test_consult_survives_repeated_queries();
    test_overlong_claim_is_rejected();
    test_negatives();
    test_chain_multihop_provenance();
    test_chain_abstains();
    test_chain_weak_and_contested();
    printf("test_reasoning_query: PASS\n");
    return 0;
}
