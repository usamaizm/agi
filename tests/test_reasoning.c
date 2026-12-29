#include "reasoning.h"

#include <assert.h>
#include <stdio.h>
#include <math.h>
#include <string.h>

/* reasoning_module() needs this contract symbol; the unit test exercises the
 * state-level API and deliberately does not initialize a runtime module. */
void module_create(Module* module, const char* name, void* state,
                   ModuleInit init, ModuleRun run, ModuleCleanup cleanup) {
    (void)module;
    (void)name;
    (void)state;
    (void)init;
    (void)run;
    (void)cleanup;
}

int main(void) {
    ReasoningState state;
    reasoning_init(&state);

    /* Eviction must preserve an externally owned source pointer. */
    ReasoningState eviction_state;
    ReasoningHypothesis external_source = {0};
    reasoning_init(&eviction_state);
    for (int i = 0; i < MAX_HYPOTHESES; ++i) {
        char claim[32];
        snprintf(claim, sizeof(claim), "eviction claim %d", i);
        assert(reasoning_add_hypothesis(&eviction_state, claim, 0.5f) == i);
    }
    eviction_state.adv_conclusion_count = 1;
    eviction_state.adv_conclusions[0].source_hypothesis = &external_source;
    assert(reasoning_add_hypothesis(&eviction_state, "replacement claim", 0.5f)
           == MAX_HYPOTHESES - 1);
    assert(eviction_state.adv_conclusions[0].source_hypothesis == &external_source);

    assert(state.strategy_count == 4);
    for (int i = 0; i < state.strategy_count; ++i)
        assert(state.strategies[i].effectiveness == 0.5f);

    assert(reasoning_add_hypothesis(NULL, "claim", 0.5f) == -1);
    assert(reasoning_add_hypothesis(&state, "", 0.5f) == -1);
    assert(reasoning_add_hypothesis(&state, "invalid", NAN) == -1);

    int h0 = reasoning_add_hypothesis(&state, "rain causes wet ground", 0.5f);
    assert(h0 == 0);
    assert(reasoning_add_evidence(&state, "unscoped evidence", 1.0f) == 0);
    assert(reasoning_verify_hypothesis(&state, h0) == -1);

    assert(reasoning_add_evidence_for_hypothesis(
        &state, h0, "observed after rain", 0.9f, true) == 1);
    assert(reasoning_add_evidence_for_hypothesis(
        &state, h0, "one contrary observation", 0.1f, false) == 2);
    assert(reasoning_verify_hypothesis(&state, h0) == 0);
    assert(state.hypotheses[h0].support_count == 1);
    assert(state.hypotheses[h0].contradiction_count == 1);
    assert(state.hypotheses[h0].verified);
    assert(reasoning_deduct(&state, h0) == 0);
    assert(strcmp(state.adv_conclusions[0].statement,
                  "rain causes wet ground") == 0);
    assert(state.adv_conclusions[0].source_hypothesis == &state.hypotheses[h0]);

    assert(reasoning_add_evidence_for_hypothesis(
        &state, h0, "strong counterexample", 0.8f, false) == 3);
    assert(reasoning_verify_hypothesis(&state, h0) == -1);
    assert(!state.hypotheses[h0].verified);
    assert(reasoning_deduct(&state, h0) == -1);

    int h1 = reasoning_add_hypothesis(&state, "repeated pattern", 0.5f);
    assert(h1 == 1);
    assert(reasoning_add_evidence_for_hypothesis(
        &state, h1, "observation one", 0.4f, true) == 4);
    assert(reasoning_add_evidence_for_hypothesis(
        &state, h1, "observation two", 0.4f, true) == 5);
    assert(reasoning_induce(&state) == 0);
    assert(state.adv_conclusion_count == 2);
    assert(state.adv_conclusions[1].source_hypothesis == &state.hypotheses[h1]);

    /* Milestone C extension: contradiction-pair fixture exercising the
     * contradiction >= 0.2 boundary (design §11.2). The verify rule is
     * support >= 0.8, support > contradiction, contradiction < 0.2. */
    int h2 = reasoning_add_hypothesis(&state, "oak is a tree", 0.5f);
    assert(h2 == 2);
    assert(reasoning_add_evidence_for_hypothesis(
        &state, h2, "field guide entry", 0.9f, true) == 6);
    assert(reasoning_add_evidence_for_hypothesis(
        &state, h2, "one dissenting report", 0.15f, false) == 7);
    /* 0.15 < 0.2: still verified. */
    assert(reasoning_verify_hypothesis(&state, h2) == 0);
    assert(state.hypotheses[h2].verified);
    assert(state.hypotheses[h2].support_count == 1);
    assert(state.hypotheses[h2].contradiction_count == 1);
    assert(reasoning_deduct(&state, h2) == 0);
    assert(state.adv_conclusions[2].source_hypothesis ==
           &state.hypotheses[h2]);
    /* One more contradicting report brings the total to 0.20, which is
     * NOT below the 0.2 ceiling: the hypothesis stops verifying. */
    assert(reasoning_add_evidence_for_hypothesis(
        &state, h2, "second dissenting report", 0.05f, false) == 8);
    assert(reasoning_verify_hypothesis(&state, h2) == -1);
    assert(!state.hypotheses[h2].verified);
    assert(state.hypotheses[h2].contradiction_count == 2);
    assert(reasoning_deduct(&state, h2) == -1);
    /* The boundary is exact: a contradiction total just under 0.2
     * verifies, at 0.2 it does not. */
    int h3 = reasoning_add_hypothesis(&state, "birch is a tree", 0.5f);
    assert(h3 == 3);
    assert(reasoning_add_evidence_for_hypothesis(
        &state, h3, "field guide entry", 0.9f, true) == 9);
    assert(reasoning_add_evidence_for_hypothesis(
        &state, h3, "dissent just under the ceiling", 0.19f, false) == 10);
    assert(reasoning_verify_hypothesis(&state, h3) == 0);
    assert(state.hypotheses[h3].verified);

    assert(reasoning_add_evidence(&state, "bad nan", NAN) == -1);
    assert(reasoning_add_evidence(&state, "bad negative", -0.1f) == -1);
    assert(reasoning_add_evidence(&state, "bad high", 1.1f) == -1);
    assert(reasoning_add_evidence_for_hypothesis(
        &state, MAX_HYPOTHESES, "orphan", 0.5f, true) == -1);
    assert(reasoning_add_adv_conclusion(
        &state, "bad certainty", REASONING_DEDUCTIVE, NAN) == -1);

    /* Corrupt persisted/caller-owned counts must fail closed before the
     * bounded retention helpers index or shift fixed-size arrays. */
    ReasoningState corrupt = state;
    corrupt.hypothesis_count = MAX_HYPOTHESES + 1;
    assert(reasoning_add_hypothesis(&corrupt, "must not write", 0.5f) == -1);
    assert(corrupt.hypothesis_count == MAX_HYPOTHESES + 1);
    corrupt = state;
    corrupt.evidence_count = MAX_EVIDENCE + 1;
    assert(reasoning_add_evidence(&corrupt, "must not write", 0.5f) == -1);
    assert(corrupt.evidence_count == MAX_EVIDENCE + 1);
    corrupt = state;
    corrupt.adv_conclusion_count = MAX_ADVANCED_CONCLUSIONS + 1;
    assert(reasoning_add_adv_conclusion(
        &corrupt, "must not write", REASONING_DEDUCTIVE, 0.5f) == -1);
    assert(corrupt.adv_conclusion_count == MAX_ADVANCED_CONCLUSIONS + 1);

    reasoning_infer(&state, "rain", "wet", 0.8f);
    reasoning_infer(&state, "wet", "slippery", 0.7f);
    reasoning_infer(&state, "unrelated", "independent", 0.9f);
    reasoning_infer(&state, "bad", "nan", NAN);
    assert(state.inference_count == 3);

    reasoning_build_chain(&state);
    assert(state.chain_count == 1);
    assert(state.chains[0].length == 2);
    assert(strcmp(state.chains[0].chain[0], "wet") == 0);
    assert(strcmp(state.chains[0].chain[1], "slippery") == 0);
    assert(fabsf(state.chains[0].strength - 0.56f) < 0.0001f);

    reasoning_run(&state);
    int conclusions = state.conclusion_count;
    int chains = state.chain_count;
    for (int i = 0; i < 10; ++i) reasoning_run(&state);
    assert(state.conclusion_count == conclusions);
    assert(state.chain_count == chains);
    for (int i = 0; i < state.strategy_count; ++i)
        assert(state.strategies[i].use_count == 0);

    assert(reasoning_abduce(&state) == -1);
    assert(reasoning_analogize(&state, h0) == -1);
    assert(reasoning_infer_causal(&state, h0, h1) == -1);

    reasoning_think(&state, "bounded thought");
    assert(strcmp(reasoning_get(&state), "bounded thought") == 0);
    state.current_thought = MAX_THOUGHTS;
    assert(reasoning_get(&state) == NULL);
    return 0;
}
