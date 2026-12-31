/* tests/test_chain_search.c — verifier-guided chain search
 * (frontier slice 1).
 *
 * Covers: beam finds the strong chain the shortest-chain consult
 * misses; per-hop process scores reflect confidence and source
 * calibration; budget governor caps expansions and scales with
 * difficulty; abstain-after-search counted separately;
 * ACCEPTED-only preserved (PROPOSED hop never used, contested hop
 * skipped); bad input rejected.
 */
#include "chain_search.h"
#include "knowledge_graph.h"
#include "tests/kg_seed_accepted.h"
#include "reasoning.h"

#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

void module_create(Module *module, const char *name, void *state,
                   ModuleInit init, ModuleRun run, ModuleCleanup cleanup) {
    (void)module; (void)name; (void)state;
    (void)init; (void)run; (void)cleanup;
}

static Assertion mk(const char *s, const char *p, const char *o,
                    float conf, const char *source) {
    Assertion a;
    memset(&a, 0, sizeof(a));
    strcpy(a.subject, s);
    strcpy(a.predicate, p);
    strcpy(a.object, o);
    a.category = ASSERT_INTERPRETIVE;
    a.source_type = SRC_TEXT_PARSE;
    strcpy(a.source_id, source);
    strcpy(a.method, "fixture");
    a.episode_id = -1;
    a.confidence = conf;
    a.status = ASSERT_ACCEPTED;
    a.supersedes_id = -1;
    a.retracts_id = -1;
    return a;
}

static void add(Assertion a) {
    /* Truth hardening: ACCEPTED premises seed via v2 restore only. */
    if (a.status == ASSERT_ACCEPTED) assert(kg_seed_accepted(&a) > 0);
    else assert(kg_assert_add(&a) > 0);
}

static ChainSearchConfig cfg_default(void) {
    ChainSearchConfig c;
    memset(&c, 0, sizeof(c));
    c.beam_width = 4;
    c.max_hops = 4;
    c.max_expansions = 64;
    c.verify_threshold = 0.5f;
    return c;
}

static float brier_bad_source(const char *source, void *ctx) {
    (void)ctx;
    if (strcmp(source, "bad-source") == 0) return 0.9f;
    return -1.0f; /* no record: neutral */
}

static void test_beam_finds_stronger_chain(void) {
    assert(kg_init() == 0);
    /* Direct weak hop vs strong two-hop: shortest-chain consult
     * takes the direct 0.30; beam search must prefer
     * 0.95 x 0.95 x 0.9 = 0.812. */
    add(mk("sparrow", "causes", "animal", 0.30f, "fixture"));
    add(mk("sparrow", "causes", "bird", 0.95f, "fixture"));
    add(mk("bird", "causes", "animal", 0.95f, "fixture"));

    ReasoningState r;
    reasoning_init(&r);
    ReasoningChainAnswer shortest;
    assert(reasoning_consult_chain(&r, "sparrow", "causes", "animal",
                                   4, &shortest) == 0);
    assert(shortest.found && shortest.hop_count == 1);

    ChainSearchConfig c = cfg_default();
    ChainSearchResult res;
    assert(chain_search_run("sparrow", "causes", "animal", &c, &res) == 0);
    assert(res.found && res.verified && !res.abstained_after_search);
    assert(res.hop_count == 2);
    assert(strcmp(res.nodes[1], "bird") == 0);
    assert(fabsf(res.strength - 0.81225f) < 0.001f);
    assert(fabsf(res.hop_scores[0] - 0.95f) < 0.001f);
    assert(res.expansions_used > 0 &&
           res.expansions_used <= res.expansions_budget);
    printf("[chain-search] beam prefers strong 2-hop %.3f over weak "
           "direct %.2f\n", (double)res.strength, 0.30);
    kg_cleanup();
}

static void test_calibration_process_score(void) {
    assert(kg_init() == 0);
    /* Equal confidence, different source calibration: the hop from
     * the badly calibrated source scores 0.9 x (1-0.9) = 0.09 and
     * loses to the neutral-source path. */
    add(mk("a", "causes", "b", 0.9f, "bad-source"));
    add(mk("b", "causes", "d", 0.9f, "fixture"));
    add(mk("a", "causes", "c", 0.9f, "fixture"));
    add(mk("c", "causes", "d", 0.9f, "fixture"));

    ChainSearchConfig c = cfg_default();
    c.brier_for_source = brier_bad_source;
    ChainSearchResult res;
    assert(chain_search_run("a", "causes", "d", &c, &res) == 0);
    assert(res.found && strcmp(res.nodes[1], "c") == 0);
    printf("[chain-search] calibration factor steers beam to "
           "well-calibrated source\n");
    kg_cleanup();
}

static void test_budget_governor(void) {
    ChainSearchConfig c = cfg_default();
    assert(chain_search_budget(&c) == 16); /* quarter of 64 */
    c.impasse_count = 2;
    c.conflict_count = 2;
    assert(chain_search_budget(&c) == 48); /* + eighth each signal */
    c.impasse_count = 100;
    assert(chain_search_budget(&c) == 64); /* capped */
    c.beam_width = 0;
    assert(chain_search_budget(&c) == -1);

    assert(kg_init() == 0);
    /* Wide fan-out, tiny budget: governor stops the search and
     * the abstention is counted as after-search. */
    for (int i = 0; i < 10; ++i) {
        char mid[16];
        snprintf(mid, sizeof(mid), "mid%d", i);
        add(mk("root", "causes", mid, 0.9f, "fixture"));
        add(mk(mid, "causes", "leaf", 0.9f, "fixture"));
    }
    c = cfg_default();
    c.max_expansions = 4; /* budget = 1 expansion */
    ChainSearchResult res;
    assert(chain_search_run("root", "causes", "leaf", &c, &res) == 0);
    assert(res.expansions_used <= res.expansions_budget);
    assert(res.budget_exhausted && res.abstained_after_search &&
           !res.found);
    printf("[chain-search] budget caps expansions at %d, abstains "
           "after search\n", res.expansions_budget);
    kg_cleanup();
}

static void test_accepted_only_and_contested(void) {
    assert(kg_init() == 0);
    /* PROPOSED hop is never used. */
    Assertion proposed = mk("x", "is_a", "y", 0.99f, "fixture");
    proposed.status = ASSERT_PROPOSED;
    add(proposed);
    add(mk("y", "is_a", "z", 0.99f, "fixture"));
    ChainSearchConfig c = cfg_default();
    ChainSearchResult res;
    assert(chain_search_run("x", "is_a", "z", &c, &res) == 0);
    assert(!res.found && res.abstained_after_search);

    /* Contested hop (accepted negated twin) is skipped, counted. */
    add(mk("p", "causes", "q", 0.9f, "fixture"));
    add(mk("p", "NOT causes", "q", 0.9f, "other"));
    assert(chain_search_run("p", "causes", "q", &c, &res) == 0);
    assert(!res.found && res.abstained_after_search);
    /* Store lifecycle disputes both polarity twins at add time, so
     * the positive hop is DISPUTED and never expanded; the
     * contested counter covers twins that arrive disputed while an
     * accepted record stands. Either way: no chain through conflict. */

    /* Non-transitive predicate and self-chain abstain. */
    assert(chain_search_run("y", "likes", "z", &c, &res) == 0);
    assert(res.abstained_after_search && res.expansions_used == 0);
    assert(chain_search_run("y", "is_a", "y", &c, &res) == 0);
    assert(res.abstained_after_search);

    /* Bad input rejected. */
    assert(chain_search_run(NULL, "is_a", "z", &c, &res) == -1);
    c.max_hops = 99;
    assert(chain_search_run("y", "is_a", "z", &c, &res) == -1);
    printf("[chain-search] ACCEPTED-only, contested skipped, "
           "abstentions counted\n");
    kg_cleanup();
}

int main(void) {
    test_beam_finds_stronger_chain();
    test_calibration_process_score();
    test_budget_governor();
    test_accepted_only_and_contested();
    printf("test_chain_search: OK\n");
    return 0;
}
