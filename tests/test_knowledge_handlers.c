/* Dummy-handler tranche 44: knowledge-cluster handler
 * contracts (the final dummy set, 269/269). Every handler is
 * a totals-only assertion validated exactly against current
 * live state; unknown types and malformed payloads reject
 * (-1) with state untouched, and accepting mutates nothing
 * either. Facts, assertions (including PROPOSED/ACCEPTED
 * status), experiences, patterns, skills, and learned
 * concepts change only through the explicit module APIs: no
 * message can teach, promote, or record a success. The
 * random knowledge dynamics are removed (owner ruling
 * 2026-12-19): a knowledge tick invents no observation,
 * decays no association, runs no inference, and does not
 * increment curiosity. */
#include "knowledge.h"
#include "knowledge_graph.h"
#include "learning.h"
#include "learn.h"
#include "language.h"
#include "event_bus.h"
#include "port.h"

#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Stubs for symbols the cluster references but this test does
 * not link (test_knowledge_merge precedent): the language
 * singleton is a controllable fake so knowledge_run's token
 * pattern learning is exercised, and event publication is
 * unavailable here (a publish failure must never roll back a
 * committed assertion). */
static LanguageState fake_language;
LanguageState* language_module_state(void) { return &fake_language; }
EventBusState* event_bus_module_state(void) { return NULL; }
int event_bus_publish(EventBusState* bus, EventBusType type,
                      const char* source, const char* payload) {
    (void)bus; (void)type; (void)source; (void)payload;
    return -1;
}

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

static int taught_status_count(const char* subject, const char* object,
                               int status) {
    Assertion found[8];
    return kg_assert_query_all(subject, "taught", object, status,
                               found, 8);
}

static void test_knowledge(void) {
    assert(sizeof(KnowledgeReportMsg) <= MAX_MESSAGE_SIZE);
    knowledge_init(NULL);
    knowledge_run(NULL);
    knowledge_cleanup(NULL);
    remove("knowledge.dat");
    remove("knowledge_graph.dat");
    kg_cleanup();
    memset(&fake_language, 0, sizeof(fake_language));

    KnowledgeState* k = knowledge_module_state();
    knowledge_init(k);
    /* Seeded state preserved exactly: 11 seed facts, curiosity
     * 0.5, no observations/patterns/associations yet. */
    assert(k->fact_count == 11);
    assert(k->curiosity == 0.5f);
    assert(knowledge_count(k) == 11);
    assert(knowledge_query(k, "i_exist"));

    KnowledgeReportMsg good;
    memset(&good, 0, sizeof(good));
    good.fact_count = 11;
    good.curiosity = 0.5f;
    good.learning_rate = 1.0f;
    good.meta_learning_rate = 0.5f;
    static KnowledgeState before;
    before = *k;
    Message msg = notify(&good, sizeof(good));
    assert(knowledge_handle_message(&msg) == 0);
    assert(memcmp(&before, k, sizeof(before)) == 0);
    reject_all_types(knowledge_handle_message, &good, sizeof(good));
    assert(memcmp(&before, k, sizeof(before)) == 0);

    /* Claiming a taught fact or drifted curiosity rejects. */
    KnowledgeReportMsg bad = good;
    bad.fact_count = 12;
    msg = notify(&bad, sizeof(bad));
    assert(knowledge_handle_message(&msg) == -1);
    bad = good;
    bad.curiosity = 0.51f;
    msg = notify(&bad, sizeof(bad));
    assert(knowledge_handle_message(&msg) == -1);
    bad = good;
    bad.save_dirty = 2;
    msg = notify(&bad, sizeof(bad));
    assert(knowledge_handle_message(&msg) == -1);
    assert(memcmp(&before, k, sizeof(before)) == 0);

    /* Explicit associations, then 100 ticks: no random
     * observation is invented, no association decays, no
     * inference runs, curiosity does not move. Patterns are
     * still learned from the language module's real tokens. */
    knowledge_associate(k, "alpha", "beta");
    knowledge_associate(k, "beta", "gamma");
    assert(k->association_count == 2);
    strcpy(fake_language.tokens[0], "hello");
    fake_language.token_count = 1;
    for (int i = 0; i < 100; i++) knowledge_run(k);
    fake_language.token_count = 0;
    assert(k->fact_count == 11);
    assert(k->curiosity == 0.5f);
    assert(k->association_count == 2);
    assert(k->associations[0].strength == 1.0f);
    assert(k->associations[1].strength == 1.0f);
    assert(k->inference_count == 0);
    assert(k->successful_inferences == 0);
    assert(k->pattern_count == 1);
    assert(k->last_learned_count == 11);

    /* knowledge_observe invents nothing any more. */
    knowledge_observe(k, 42);
    knowledge_observe(NULL, -1);
    assert(k->fact_count == 11);
    assert(k->observation_count == 0);
    assert(k->curiosity == 0.5f);

    /* Explicit inference and decay still work on request. */
    assert(knowledge_infer(k) == 1);
    assert(k->inference_count == 1);
    assert(k->successful_inferences == 1);
    knowledge_strengthen_associations(k);
    assert(k->associations[0].strength > 0.98f &&
           k->associations[0].strength < 1.0f);
    const char* recalled = knowledge_recall_associated(k, "alpha");
    assert(recalled != NULL && strcmp(recalled, "beta") == 0);
    assert(knowledge_recall_associated(k, "") == NULL);
    assert(knowledge_recall_associated(k, NULL) == NULL);

    /* Hardening: empty/over-long/newline facts and oversize
     * association names reject instead of truncating. */
    char long_fact[MAX_FACT_LEN + 8];
    memset(long_fact, 'x', sizeof(long_fact) - 1);
    long_fact[sizeof(long_fact) - 1] = '\0';
    assert(knowledge_add(k, "", -1) == -1);
    assert(knowledge_add(k, long_fact, -1) == -1);
    assert(knowledge_add(k, "two\nfacts", -1) == -1);
    assert(knowledge_add(k, NULL, -1) == -1);
    assert(k->fact_count == 11);
    knowledge_associate(k, "a-name-that-is-far-too-long-to-fit", "beta");
    knowledge_associate(k, "", "beta");
    assert(k->association_count == 2);
    char long_word[48];
    memset(long_word, 'a', sizeof(long_word) - 1);
    long_word[sizeof(long_word) - 1] = '\0';
    knowledge_learn_pattern(k, long_word);
    assert(k->pattern_count == 1);

    /* Categorize/recall: deterministic first fact, every time. */
    knowledge_categorize(k, "i_exist", "seed");
    knowledge_categorize(k, "i_can_learn", "seed");
    knowledge_categorize(k, "i_exist",
                         "a-category-name-that-is-too-long");
    assert(k->category_count == 1);
    for (int i = 0; i < 20; i++) {
        const char* first = knowledge_recall_category(k, "seed");
        assert(first != NULL && strcmp(first, "i_exist") == 0);
    }
    assert(knowledge_recall_category(k, "missing") == NULL);
    assert(knowledge_recall_category(k, "") == NULL);

    /* split_rule: a result that does not fit fails outright. */
    char condition[128] = {0};
    char tiny_result[4] = {0};
    assert(knowledge_split_rule("sky = blue", condition,
                                sizeof(condition), tiny_result,
                                sizeof(tiny_result)) == 0);

    /* Teach path preserved: PROPOSED only, duplicate and
     * invalid shapes change nothing. */
    assert(knowledge_teach(k, "sky = blue") == KNOWLEDGE_TEACH_OK);
    assert(k->fact_count == 12);
    assert(k->save_dirty == 0);
    assert(taught_status_count("sky", "blue", ASSERT_PROPOSED) == 1);
    assert(taught_status_count("sky", "blue", ASSERT_ACCEPTED) == 0);
    assert(knowledge_teach(k, "sky = blue") ==
           KNOWLEDGE_TEACH_DUPLICATE);
    assert(knowledge_teach(k, "no equals here") ==
           KNOWLEDGE_TEACH_INVALID);
    assert(k->fact_count == 12);

    /* Exact totals after the explicit work above. */
    memset(&good, 0, sizeof(good));
    good.fact_count = 12;
    good.last_learned_count = 11;
    good.observation_count = 1; /* teach source recorded */
    good.pattern_count = 1;
    good.association_count = 2;
    good.category_count = 1;
    good.inference_count = 1;
    good.successful_inferences = 1;
    good.curiosity = 0.5f;
    good.learning_rate = 1.0f;
    good.meta_learning_rate = k->meta_learning_rate;
    before = *k;
    msg = notify(&good, sizeof(good));
    assert(knowledge_handle_message(&msg) == 0);
    assert(memcmp(&before, k, sizeof(before)) == 0);
}

static void test_knowledge_graph(void) {
    assert(sizeof(KnowledgeGraphReportMsg) <= MAX_MESSAGE_SIZE);
    /* The teach mirror from test_knowledge is the only
     * assertion: PROPOSED, never ACCEPTED. */
    KnowledgeGraphReportMsg good;
    memset(&good, 0, sizeof(good));
    good.assertion_count = 1;
    good.proposed_count = 1;
    good.next_id = 2;
    Message msg = notify(&good, sizeof(good));
    assert(knowledge_graph_handle_message(&msg) == 0);
    reject_all_types(knowledge_graph_handle_message, &good,
                     sizeof(good));

    /* A report claiming a promotion rejects untouched. */
    KnowledgeGraphReportMsg bad = good;
    bad.proposed_count = 0;
    bad.accepted_count = 1;
    msg = notify(&bad, sizeof(bad));
    assert(knowledge_graph_handle_message(&msg) == -1);
    assert(taught_status_count("sky", "blue", ASSERT_PROPOSED) == 1);
    assert(taught_status_count("sky", "blue", ASSERT_ACCEPTED) == 0);

    /* Bare triples enter PROPOSED (owner decision 2026-12-10);
     * empty/oversize triples reject. */
    assert(kg_add("oak", "is_a", "tree") == 0);
    assert(kg_add("", "is_a", "tree") == -1);
    char long_subject[80];
    memset(long_subject, 's', sizeof(long_subject) - 1);
    long_subject[sizeof(long_subject) - 1] = '\0';
    assert(kg_add(long_subject, "is_a", "tree") == -1);
    memset(&good, 0, sizeof(good));
    good.assertion_count = 2;
    good.proposed_count = 2;
    good.next_id = 3;
    msg = notify(&good, sizeof(good));
    assert(knowledge_graph_handle_message(&msg) == 0);

    /* Truth hardening: promotion to ACCEPTED is fail-closed until a
     * basis-recording path is ruled on; totals stay PROPOSED-only. */
    Assertion found[4];
    assert(kg_assert_query_all("oak", "is_a", "tree", -1, found, 4) == 1);
    assert(kg_assert_set_status(found[0].id, ASSERT_ACCEPTED, NULL) == -1);
    memset(&good, 0, sizeof(good));
    good.assertion_count = 2;
    good.proposed_count = 2;
    good.accepted_count = 0;
    good.next_id = 3;
    msg = notify(&good, sizeof(good));
    assert(knowledge_graph_handle_message(&msg) == 0);
    bad = good;
    bad.accepted_count = 1;
    bad.proposed_count = 1;
    msg = notify(&bad, sizeof(bad));
    assert(knowledge_graph_handle_message(&msg) == -1);

    /* Module wrapper: node/edge adds dedup, oversize rejects,
     * query returns non-label objects. */
    KnowledgeGraphState kg;
    memset(&kg, 0, sizeof(kg));
    knowledge_graph_add_node(&kg, "self", "I");
    knowledge_graph_add_node(&kg, "self", "me");
    assert(kg.node_count == 1);
    knowledge_graph_add_node(&kg, long_subject, "I");
    assert(kg.node_count == 1);
    knowledge_graph_add_edge(&kg, "self", "learn", "enables");
    knowledge_graph_add_edge(&kg, "self", "learn", "enables");
    assert(kg.edge_count == 1);
    int result_count = -1;
    const char** results = knowledge_graph_query(&kg, "self",
                                                 &result_count);
    assert(results != NULL && result_count == 1);
    assert(strcmp(results[0], "learn") == 0);
    assert(knowledge_graph_query(NULL, "self", &result_count) == NULL);
    assert(knowledge_graph_query(&kg, NULL, &result_count) == NULL);

    /* A functional conflict disputes both sides and records a
     * dispute; the report must say so exactly. */
    assert(kg_add("oak", "is_a", "shrub") == 0);
    memset(&good, 0, sizeof(good));
    good.assertion_count = 5;
    good.proposed_count = 3;
    good.disputed_count = 2;
    good.dispute_count = 1;
    good.next_id = 6;
    msg = notify(&good, sizeof(good));
    assert(knowledge_graph_handle_message(&msg) == 0);
    bad = good;
    bad.dispute_count = 0;
    msg = notify(&bad, sizeof(bad));
    assert(knowledge_graph_handle_message(&msg) == -1);
    assert(kg_dispute_count() == 1);
}

static void test_learning(void) {
    assert(sizeof(LearningReportMsg) <= MAX_MESSAGE_SIZE);
    learning_init(NULL);
    learning_run(NULL);
    LearningState* l = learning_module_state();
    learning_init(l);

    LearningReportMsg good;
    memset(&good, 0, sizeof(good));
    good.learning_rate = 0.1f;
    good.decay_rate = 0.01f;
    good.reinforcement_strength = 0.5f;
    static LearningState before;
    before = *l;
    Message msg = notify(&good, sizeof(good));
    assert(learning_handle_message(&msg) == 0);
    assert(memcmp(&before, l, sizeof(before)) == 0);
    reject_all_types(learning_handle_message, &good, sizeof(good));

    /* Claiming a learned skill or a success rejects. */
    LearningReportMsg bad = good;
    bad.learned_skill_count = 1;
    bad.skill_count = 1;
    msg = notify(&bad, sizeof(bad));
    assert(learning_handle_message(&msg) == -1);
    assert(memcmp(&before, l, sizeof(before)) == 0);

    /* Explicit work: bare practice records only, scored
     * practice grows proficiency, experience/pattern stores
     * move only through their APIs. */
    assert(learning_acquire_skill(l, "rain") == 0);
    assert(learning_acquire_skill(l, "rain") == -1);
    assert(learning_practice_skill(l, "rain") == 0);
    assert(learning_get_skill_proficiency(l, "rain") == 0.1f);
    assert(learning_record_scored_practice(l, "rain") == 0);
    assert(learning_get_skill_proficiency(l, "rain") > 0.18f);
    float input[8] = {0.5f, 0, 0, 0, 0, 0, 0, 0};
    float output[4] = {1.0f, 0, 0, 0};
    assert(learning_add_experience(l, input, output, 1.0f) == 0);
    float weights[8] = {0.5f, 0, 0, 0, 0, 0, 0, 0};
    assert(learning_add_pattern(l, weights, 0.0f) == 0);
    assert(learning_forget_pattern(l, 0) == 0);

    memset(&good, 0, sizeof(good));
    good.exp_count = 1;
    good.exp_index = 1;
    good.pattern_count = 1;
    good.active_pattern_count = 0;
    good.skill_count = 1;
    good.learned_skill_count = 0;
    good.total_learnings = 1;
    good.successful_learnings = 1;
    good.learning_rate = 0.1f;
    good.decay_rate = 0.01f;
    good.reinforcement_strength = 0.5f;
    good.overall_accuracy = 1.0f;
    before = *l;
    msg = notify(&good, sizeof(good));
    assert(learning_handle_message(&msg) == 0);
    /* Validating a report applies no skill decay. */
    assert(memcmp(&before, l, sizeof(before)) == 0);

    /* Tick semantics preserved: one grace tick, then decay. */
    float proficiency = learning_get_skill_proficiency(l, "rain");
    learning_run(l);
    assert(l->run_ticks == 1);
    assert(learning_get_skill_proficiency(l, "rain") == proficiency);
    learning_run(l);
    assert(l->run_ticks == 2);
    assert(learning_get_skill_proficiency(l, "rain") < proficiency);
    bad = good;
    bad.run_ticks = 1;
    msg = notify(&bad, sizeof(bad));
    assert(learning_handle_message(&msg) == -1);
    good.run_ticks = 2;
    before = *l;
    msg = notify(&good, sizeof(good));
    assert(learning_handle_message(&msg) == 0);
    assert(memcmp(&before, l, sizeof(before)) == 0);

    /* Non-finite recall/recognition inputs reject. */
    float nan_input[8] = {NAN, 0, 0, 0, 0, 0, 0, 0};
    float recalled[4] = {0};
    assert(learning_recall(l, nan_input, recalled) == -1);
    assert(learning_recognize_pattern(l, nan_input) == -1);

    /* A corrupt count fails closed instead of walking off
     * the skill table. */
    LearningState corrupt;
    memset(&corrupt, 0, sizeof(corrupt));
    learning_init(&corrupt);
    corrupt.skill_count = MAX_SKILLS + 1;
    learning_run(&corrupt);
    assert(corrupt.run_ticks == 0);
}

static void test_learn(void) {
    assert(sizeof(LearnReportMsg) <= MAX_MESSAGE_SIZE);
    learn_init(NULL);
    learn_run(NULL);
    LearnState* l = learn_module_state();
    learn_init(l);
    assert(l->learning_rate == 0.5f && l->retention_rate == 0.95f);

    LearnReportMsg good;
    memset(&good, 0, sizeof(good));
    good.learning_rate = 0.5f;
    good.retention_rate = 0.95f;
    static LearnState before;
    before = *l;
    Message msg = notify(&good, sizeof(good));
    assert(learn_handle_message(&msg) == 0);
    assert(memcmp(&before, l, sizeof(before)) == 0);
    reject_all_types(learn_handle_message, &good, sizeof(good));

    /* Explicit teacher/concept work; duplicates, oversize
     * names, and non-finite/out-of-range values reject
     * instead of truncating or shadowing. */
    assert(learn_add_teacher(l, "ada", 0.8f) == 0);
    assert(learn_add_teacher(l, "ada", 0.1f) == -1);
    assert(learn_add_teacher(l, "a-teacher-name-that-is-too-long-x",
                             0.5f) == -1);
    assert(learn_add_teacher(l, "bob", NAN) == -1);
    assert(learn_add_teacher(l, "bob", 1.5f) == -1);
    assert(l->teacher_count == 1);
    assert(learn_from_teacher(l, "ada", "gravity") == 0);
    assert(l->learned[0].strength > 0.39f &&
           l->learned[0].strength < 0.41f);
    assert(learn_from_teacher(l, "ada", "gravity") == -1);
    assert(learn_from_teacher(l, "nobody", "orbits") == -1);
    assert(learn_add(l, "orbits", 0.5f) == 0);
    assert(learn_add(l, "orbits", 0.9f) == -1);
    assert(learn_add(l, "", 0.5f) == -1);
    assert(learn_add(l, "tides", NAN) == -1);
    assert(learn_add(l, "tides", 2.0f) == -1);
    char long_concept[64];
    memset(long_concept, 'c', sizeof(long_concept) - 1);
    long_concept[sizeof(long_concept) - 1] = '\0';
    assert(learn_add(l, long_concept, 0.5f) == -1);
    assert(l->learned_count == 2);
    assert(learn_recall(l, "gravity") == 0);
    assert(learn_recall(l, "missing") == -1);
    assert(learn_recall(l, "") == -1);

    memset(&good, 0, sizeof(good));
    good.learned_count = 2;
    good.teacher_count = 1;
    good.total_recalls = 1;
    good.learning_rate = 0.5f;
    good.retention_rate = 0.95f;
    strcpy(good.last_concept, "orbits");
    strcpy(good.last_teacher, "ada");
    before = *l;
    msg = notify(&good, sizeof(good));
    assert(learn_handle_message(&msg) == 0);
    /* Validating a report applies no retention decay. */
    assert(memcmp(&before, l, sizeof(before)) == 0);

    LearnReportMsg bad = good;
    bad.learned_count = 3;
    msg = notify(&bad, sizeof(bad));
    assert(learn_handle_message(&msg) == -1);
    bad = good;
    memset(bad.last_concept, 0, sizeof(bad.last_concept));
    strcpy(bad.last_concept, "gravity");
    msg = notify(&bad, sizeof(bad));
    assert(learn_handle_message(&msg) == -1);
    bad = good;
    bad.last_concept[10] = 'x'; /* non-zero padding */
    msg = notify(&bad, sizeof(bad));
    assert(learn_handle_message(&msg) == -1);
    assert(memcmp(&before, l, sizeof(before)) == 0);

    /* Explicit tick still applies retention decay. */
    float strength = l->learned[1].strength;
    learn_run(l);
    assert(l->learned[1].strength < strength);

    /* A corrupt count fails closed. */
    LearnState corrupt;
    memset(&corrupt, 0, sizeof(corrupt));
    learn_init(&corrupt);
    corrupt.learned_count = MAX_LEARNED + 1;
    corrupt.last_learn = 12345;
    learn_run(&corrupt);
    assert(corrupt.last_learn == 12345);
}

int main(void) {
    test_knowledge();
    test_knowledge_graph();
    test_learning();
    test_learn();
    kg_cleanup();
    remove("knowledge.dat");
    remove("knowledge_graph.dat");
    puts("test_knowledge_handlers: OK");
    return 0;
}
