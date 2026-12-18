#include "cognition.h"
#include "knowledge_graph.h"
#include "learning.h"

#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

/* Milestone D4: SRC_LEARNING consolidation. A skill whose proficiency
 * stays >= 0.8 for 3 consecutive reason steps and has a causal or
 * property relation is proposed as a canonical assertion — PROPOSED
 * only, source SRC_LEARNING, confidence = proficiency. Below-threshold
 * skills and relation-less skills never propose; one proposal per
 * sustained bout; dropping below threshold re-arms. */

static int count_learning_assertions(const char* subject) {
    Assertion out[16];
    int n = kg_assert_query_all(subject, NULL, NULL, -1, out, 16);
    assert(n >= 0);
    int count = 0;
    for (int i = 0; i < n; i++)
        if (out[i].source_type == SRC_LEARNING) count++;
    return count;
}

static void add_relation(Cognition* c, const char* from, const char* to,
                         const char* type) {
    Relation* r = &c->relations[c->relation_count++];
    memset(r, 0, sizeof(*r));
    strncpy(r->from, from, sizeof(r->from) - 1);
    strncpy(r->to, to, sizeof(r->to) - 1);
    strncpy(r->type, type, sizeof(r->type) - 1);
    r->strength = 0.7f;
    r->observed = 1;
}

static Skill* add_skill(LearningState* l, const char* name, float prof) {
    assert(learning_acquire_skill(l, name) == 0);
    Skill* s = &l->skills[l->skill_count - 1];
    s->proficiency = prof;
    s->learned = prof > 0.8f;
    /* Protect from the per-10-cycle decay pass during this test. */
    s->last_practice_tick = 1000000;
    return s;
}

static void run_cycles(Cognition* c, int n) {
    for (int i = 0; i < n; i++) cognition_cycle(c);
}

int main(void) {
    kg_cleanup();
    assert(kg_init() == 0);

    Cognition* c = cognition_module_state();
    cognition_init(c);
    LearningState* l = learning_module_state();
    learning_init(l);

    Skill* rain = add_skill(l, "rain", 0.9f);
    add_skill(l, "snow", 0.5f);  /* below threshold */
    add_skill(l, "hail", 0.95f); /* no relation */
    add_relation(c, "rain", "flood", "causal");
    add_relation(c, "snow", "drift", "property");

    /* Two reason steps (cycles 2, 4): not yet sustained. */
    run_cycles(c, 4);
    assert(count_learning_assertions("rain") == 0);

    /* Third reason step (cycle 6): exactly one PROPOSED assertion. */
    run_cycles(c, 2);
    assert(count_learning_assertions("rain") == 1);
    Assertion out[4];
    int n = kg_assert_query_all("rain", "causal", "flood", -1, out, 4);
    assert(n == 1);
    assert(out[0].status == ASSERT_PROPOSED);
    assert(out[0].source_type == SRC_LEARNING);
    assert(out[0].category == ASSERT_INTERPRETIVE);
    assert(strcmp(out[0].source_id, "rain") == 0);
    assert(strcmp(out[0].method, "learning-consolidation") == 0);
    assert(fabsf(out[0].confidence - 0.9f) < 1e-6f);

    /* Same bout: no duplicate proposals; others never propose. */
    run_cycles(c, 6);
    assert(count_learning_assertions("rain") == 1);
    assert(count_learning_assertions("snow") == 0);
    assert(count_learning_assertions("hail") == 0);

    /* Drop below threshold (re-arm), restore, sustain again: a second
     * proposal, still PROPOSED only. */
    rain->proficiency = 0.5f;
    run_cycles(c, 2);
    rain->proficiency = 0.85f;
    run_cycles(c, 6);
    assert(count_learning_assertions("rain") == 2);
    n = kg_assert_query_all("rain", NULL, NULL, ASSERT_ACCEPTED, out, 4);
    assert(n == 0); /* consolidation never accepts */

    /* SRC_LEARNING survives persistence; out-of-range source rejected. */
    assert(kg_save("test_src_learning_kg.dat") == 0);
    kg_cleanup();
    assert(kg_load("test_src_learning_kg.dat") == 1);
    assert(count_learning_assertions("rain") == 2);
    remove("test_src_learning_kg.dat");

    Assertion bad;
    memset(&bad, 0, sizeof(bad));
    strncpy(bad.subject, "x", sizeof(bad.subject) - 1);
    strncpy(bad.predicate, "causal", sizeof(bad.predicate) - 1);
    strncpy(bad.object, "y", sizeof(bad.object) - 1);
    bad.category = ASSERT_INTERPRETIVE;
    bad.source_type = (AssertionSourceType)(SRC_LEARNING + 1);
    bad.confidence = 0.5f;
    bad.status = ASSERT_PROPOSED;
    bad.episode_id = -1;
    bad.supersedes_id = -1;
    bad.retracts_id = -1;
    assert(kg_assert_add(&bad) == -1);

    kg_cleanup();
    printf("test_learning_consolidation: PASS\n");
    return 0;
}
