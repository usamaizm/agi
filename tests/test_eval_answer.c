/* tests/test_eval_answer.c — reasoning-backed eval answer provider.
 *
 * The provider answers a structured yes/no prompt only when the
 * reasoning consult verifies the claim (or its explicit negation)
 * from ACCEPTED assertions. PROPOSED-only support, disputed
 * twins, unknown claims, and unparseable prompts abstain --
 * absence of evidence is never answered "no". The combined
 * corpus run through the provider abstains on every held-out
 * case whose premises are not ACCEPTED in the store, counted.
 */
#include "eval_answer.h"
#include "eval_runner.h"
#include "knowledge_graph.h"
#include "tests/kg_seed_accepted.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

/* reasoning_module() needs this contract symbol; the test uses
 * the state-level API and does not initialize a runtime module. */
void module_create(Module* module, const char* name, void* state,
                   ModuleInit init, ModuleRun run, ModuleCleanup cleanup) {
    (void)module;
    (void)name;
    (void)state;
    (void)init;
    (void)run;
    (void)cleanup;
}

static void add(const char* s, const char* p, const char* o, float conf,
                AssertionStatus status) {
    Assertion a;
    memset(&a, 0, sizeof(a));
    strcpy(a.subject, s);
    strcpy(a.predicate, p);
    strcpy(a.object, o);
    a.category = ASSERT_INTERPRETIVE;
    a.source_type = SRC_TEXT_PARSE;
    strcpy(a.source_id, "eval-answer-fixture");
    strcpy(a.method, "fixture");
    a.episode_id = -1;
    a.confidence = conf;
    a.status = status;
    a.supersedes_id = -1;
    a.retracts_id = -1;
    /* Truth hardening: ACCEPTED only via the v2 restore path. */
    assert((status == ASSERT_ACCEPTED ? kg_seed_accepted(&a)
                                      : kg_assert_add(&a)) > 0);
}

int main(void) {
    ReasoningState reasoning;
    EvalAnswerContext ctx;
    EvalRunnerResult result;
    const char* answer;

    assert(kg_init() == 0);
    reasoning_init(&reasoning);
    assert(eval_answer_init(&ctx, &reasoning) == 0);
    assert(eval_answer_init(NULL, &reasoning) == -1);

    /* ACCEPTED premises: direct, chain, and explicit negation. */
    add("dog", "is_a", "mammal", 0.95f, ASSERT_ACCEPTED);
    add("mammal", "is_a", "animal", 0.95f, ASSERT_ACCEPTED);
    add("whale", "NOT is_a", "fish", 0.95f, ASSERT_ACCEPTED);
    /* PROPOSED-only support must never answer. */
    add("cat", "is_a", "mammal", 0.99f, ASSERT_PROPOSED);
    /* Functional conflict: the ACCEPTED record is seeded via the
     * v2 restore path; the conflicting twin enters PROPOSED via
     * kg_assert_add, whose conflict detection marks both DISPUTED. */
    add("oak", "is_a", "tree", 0.95f, ASSERT_ACCEPTED);
    add("oak", "is_a", "shrub", 0.70f, ASSERT_PROPOSED);

    answer = eval_answer_reasoning(&ctx, "reasoning",
                                   "Is dog a mammal? yes/no");
    assert(answer && strcmp(answer, "yes") == 0);

    /* Transitive chain over ACCEPTED hops only. */
    answer = eval_answer_reasoning(&ctx, "reasoning",
                                   "Is dog an animal? yes/no");
    assert(answer && strcmp(answer, "yes") == 0);

    /* "No" only from the verified explicit negation. */
    answer = eval_answer_reasoning(&ctx, "reasoning",
                                   "Is whale a fish? yes/no");
    assert(answer && strcmp(answer, "no") == 0);

    /* PROPOSED-only, disputed, and unknown claims abstain. */
    assert(eval_answer_reasoning(&ctx, "reasoning",
                                 "Is cat a mammal? yes/no") == NULL);
    assert(eval_answer_reasoning(&ctx, "reasoning",
                                 "Is oak a tree? yes/no") == NULL);
    assert(eval_answer_reasoning(&ctx, "reasoning",
                                 "Is unicorn a horse? yes/no") == NULL);

    /* Open / unparseable prompts abstain, never guess. */
    assert(eval_answer_reasoning(&ctx, "math", "15% of 200 = ?") == NULL);
    assert(eval_answer_reasoning(&ctx, "reasoning",
                                 "What is a dog?") == NULL);
    assert(eval_answer_reasoning(NULL, "reasoning",
                                 "Is dog a mammal? yes/no") == NULL);
    assert(eval_answer_reasoning(&ctx, "reasoning", NULL) == NULL);

    assert(ctx.answered_yes == 2);
    assert(ctx.answered_no == 1);
    assert(ctx.parsed == 6);
    assert(ctx.abstained == 6);
    assert(ctx.consulted > 0);

    /* Production wiring: the combined corpus through the provider.
     * No held-out claim has ACCEPTED premises in this store, so
     * every case abstains -- counted in the denominator. */
    {
        EvalAnswerContext corpus_ctx;
        assert(eval_answer_init(&corpus_ctx, &reasoning) == 0);
        assert(eval_runner_run_combined(eval_answer_reasoning,
                                        &corpus_ctx, 1000, 1000,
                                        &result) == 0);
        assert(result.report.held_out == 32);
        assert(result.report.answered == 0);
        assert(result.report.abstained == 32);
        assert(result.report.missing == 0);
        assert(corpus_ctx.prompts == 32);
        assert(corpus_ctx.abstained == 32);
        /* Final-question extraction reaches the consult for at
         * least the structured reasoning prompts; with no
         * ACCEPTED premises they still abstain. */
        assert(corpus_ctx.parsed >= 2);
        assert(corpus_ctx.consulted > 0);
    }

    kg_cleanup();
    printf("test_eval_answer: OK\n");
    return 0;
}
