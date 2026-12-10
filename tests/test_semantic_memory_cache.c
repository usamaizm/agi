/* tests/test_semantic_memory_cache.c — semantic_memory cache vs the
 * canonical store (Milestone C, finding 5).
 *
 * Covers: a cached concept whose category the store marks DISPUTED is
 * not presented as settled (find_concept returns NULL and drops the
 * stale entry); the cache-miss fallback skips disputed twins and
 * mirrors only an uncontested category; an undisputed concept still
 * resolves.
 */
#include "knowledge_graph.h"
#include "semantic_memory.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

/* semantic_memory_module() needs module_create, and semantic_memory_run
 * needs agi_context/emit_action; the unit test exercises the state-level
 * API and deliberately does not initialize a runtime module. */
void module_create(Module *module, const char *name, void *state,
                   ModuleInit init, ModuleRun run, ModuleCleanup cleanup) {
    (void)module;
    (void)name;
    (void)state;
    (void)init;
    (void)run;
    (void)cleanup;
}

static int emitted_actions = 0;

SystemContext* agi_context(void) {
    /* Must be non-NULL, not NULL: the old tick path early-returned on a
     * NULL context, so with a NULL stub the 1000-tick test would pass
     * vacuously even with the random bump/emission restored. The
     * non-NULL sentinel forces the old code to take its bump/emission
     * path, so the test actually detects a regression. emit_action is
     * stubbed and never dereferences this pointer. */
    return (SystemContext*)1;
}

void emit_action(SystemContext* ctx, int type, float value, int module_id) {
    (void)ctx;
    (void)type;
    (void)value;
    (void)module_id;
    emitted_actions++;
}

static void test_disputed_concept_not_settled(void) {
    assert(kg_init() == 0);
    SemanticMemoryState sm;
    memset(&sm, 0, sizeof(sm));

    /* "shrub is_a tree" reads back settled while uncontested. */
    assert(semantic_memory_add_concept(&sm, "shrub", "tree", 0.9f) >= 0);
    const SemanticConcept* c = semantic_memory_find_concept(&sm, "shrub");
    assert(c != NULL);
    assert(strcmp(c->category, "tree") == 0);

    /* A conflicting "shrub is_a bush" marks both assertions DISPUTED at
     * add time. The cache must not keep presenting a category as
     * settled once the store disputes it. */
    assert(semantic_memory_add_concept(&sm, "shrub", "bush", 0.7f) >= 0);
    assert(semantic_memory_find_concept(&sm, "shrub") == NULL);

    /* An undisputed concept still resolves. */
    assert(semantic_memory_add_concept(&sm, "oak", "tree", 0.9f) >= 0);
    c = semantic_memory_find_concept(&sm, "oak");
    assert(c != NULL);
    assert(strcmp(c->category, "tree") == 0);

    printf("[semantic-memory-cache] disputed concept not settled; "
           "undisputed concept still resolves\n");
    kg_cleanup();
}

static void test_fallback_skips_disputed(void) {
    assert(kg_init() == 0);
    SemanticMemoryState sm;
    memset(&sm, 0, sizeof(sm));

    /* Both assertions disputed, cache empty: the fallback must not
     * mirror a disputed twin. */
    Assertion a;
    memset(&a, 0, sizeof(a));
    strcpy(a.subject, "elm");
    strcpy(a.predicate, "is_a");
    strcpy(a.object, "tree");
    a.category = ASSERT_FORMAL;
    a.source_type = SRC_TEXT_PARSE;
    strcpy(a.source_id, "cache-test");
    strcpy(a.method, "fixture");
    a.episode_id = -1;
    a.confidence = 0.9f;
    a.status = ASSERT_ACCEPTED;
    a.supersedes_id = -1;
    a.retracts_id = -1;
    assert(kg_assert_add(&a) > 0);
    strcpy(a.object, "shrub");
    a.confidence = 0.7f;
    assert(kg_assert_add(&a) > 0);
    assert(semantic_memory_find_concept(&sm, "elm") == NULL);

    /* A settled assertion mirrors normally. */
    Assertion b;
    memset(&b, 0, sizeof(b));
    strcpy(b.subject, "pine");
    strcpy(b.predicate, "is_a");
    strcpy(b.object, "tree");
    b.category = ASSERT_FORMAL;
    b.source_type = SRC_TEXT_PARSE;
    strcpy(b.source_id, "cache-test");
    strcpy(b.method, "fixture");
    b.episode_id = -1;
    b.confidence = 0.9f;
    b.status = ASSERT_ACCEPTED;
    b.supersedes_id = -1;
    b.retracts_id = -1;
    assert(kg_assert_add(&b) > 0);
    const SemanticConcept* c = semantic_memory_find_concept(&sm, "pine");
    assert(c != NULL);
    assert(strcmp(c->category, "tree") == 0);

    printf("[semantic-memory-cache] fallback skips disputed twins\n");
    kg_cleanup();
}


static void test_tick_is_observational(void) {
    SemanticMemoryState sm;
    memset(&sm, 0, sizeof(sm));
    sm.concept_count = 1;
    strcpy(sm.concepts[0].concept, "cedar");
    strcpy(sm.concepts[0].category, "tree");
    sm.concepts[0].confidence = 0.75f;

    emitted_actions = 0;
    for (int i = 0; i < 1000; ++i) semantic_memory_run(&sm);

    assert(sm.concept_count == 1);
    assert(sm.concepts[0].confidence == 0.75f);
    assert(emitted_actions == 0);
    puts("[semantic-memory-cache] ticks do not mutate confidence or emit rewards");
}

int main(void) {
    test_tick_is_observational();
    test_disputed_concept_not_settled();
    test_fallback_skips_disputed();
    printf("test_semantic_memory_cache: PASS\n");
    return 0;
}
