#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

#include "active_learning.h"
#include "curiosity.h"
#include "experiment_runner.h"
#include "knowledge_graph.h"
#include "tests/kg_seed_accepted.h"

static int close_to(float a, float b, float eps) {
    return fabsf(a - b) <= eps;
}

static Assertion make_assertion(const char* s, const char* p,
                                const char* o, float conf,
                                AssertionStatus status) {
    Assertion a;
    memset(&a, 0, sizeof(a));
    strcpy(a.subject, s);
    strcpy(a.predicate, p);
    strcpy(a.object, o);
    a.category = ASSERT_EMPIRICAL;
    a.source_type = SRC_API;
    strcpy(a.source_id, "test_active_learning");
    strcpy(a.method, "fixture");
    a.episode_id = -1;
    a.confidence = conf;
    a.status = status;
    a.supersedes_id = -1;
    a.retracts_id = -1;
    return a;
}

static void test_entropy_and_ranking(void) {
    assert(close_to(active_learning_entropy(0.5f), 1.0f, 1e-6f));
    assert(active_learning_entropy(0.0f) == 0.0f);
    assert(active_learning_entropy(1.0f) == 0.0f);
    assert(active_learning_entropy(-0.1f) == -1.0f);
    assert(active_learning_entropy(NAN) == -1.0f);

    ActiveLearningState s;
    active_learning_init(&s);
    /* Uncertain + cheap beats certain + cheap beats uncertain +
     * expensive, at equal value. */
    int uncertain = active_learning_add_candidate(
        &s, "rain", "causes", "wet_ground", 0.5f, 1.0f, 0.0f);
    int certain = active_learning_add_candidate(
        &s, "fire", "causes", "heat", 0.99f, 1.0f, 0.0f);
    int pricey = active_learning_add_candidate(
        &s, "moon", "causes", "tides", 0.5f, 1.0f, 99.0f);
    assert(uncertain > 0 && certain > 0 && pricey > 0);
    int ids[3];
    assert(active_learning_rank(&s, ids, 3) == 3);
    assert(ids[0] == uncertain);
    assert(ids[1] == certain);
    assert(ids[2] == pricey);

    /* Invalid and duplicate adds reject untouched. */
    int before = s.candidate_count;
    assert(active_learning_add_candidate(&s, "rain", "causes",
                                         "wet_ground", 0.5f, 1.0f,
                                         0.0f) == -1);
    assert(active_learning_add_candidate(&s, "x", "y", "z", 1.0f,
                                         1.0f, 0.0f) == -1);
    assert(active_learning_add_candidate(&s, "x", "y", "z", 0.5f,
                                         0.0f, 0.0f) == -1);
    assert(active_learning_add_candidate(&s, "x", "y", "z", 0.5f,
                                         1.0f, -1.0f) == -1);
    assert(active_learning_add_candidate(&s, "", "y", "z", 0.5f,
                                         1.0f, 0.0f) == -1);
    assert(s.candidate_count == before);
}

static void test_select_and_abstain(void) {
    ActiveLearningState s;
    active_learning_init(&s);
    /* Empty table abstains, counted. */
    assert(active_learning_select_next(&s, 0.0f, 10.0f) == 0);
    assert(s.abstentions == 1 && s.last_selected_id == 0);

    int cheap = active_learning_add_candidate(
        &s, "seed", "needs", "water", 0.6f, 1.0f, 1.0f);
    int best = active_learning_add_candidate(
        &s, "seed", "needs", "light", 0.5f, 1.0f, 50.0f);
    assert(cheap > 0 && best > 0);
    /* Budget excludes the top score; the affordable one is picked
     * rather than abstaining or overspending. */
    assert(active_learning_select_next(&s, 0.0f, 5.0f) == cheap);
    assert(s.selections == 1 && s.last_selected_id == cheap);
    /* Selected candidates leave the ranking. */
    int ids[2];
    assert(active_learning_rank(&s, ids, 2) == 1 && ids[0] == best);
    /* A bar above every score abstains instead of lowering it. */
    assert(active_learning_select_next(&s, 100.0f, 1000.0f) == 0);
    assert(s.abstentions == 2);
    assert(active_learning_select_next(&s, -1.0f, 1.0f) == -1);
    assert(active_learning_select_next(NULL, 0.0f, 1.0f) == -1);
}

static void test_outcome_bayes_and_curiosity(void) {
    curiosity_init(curiosity_get());
    ActiveLearningState s;
    active_learning_init(&s);
    int id = active_learning_add_candidate(
        &s, "ice", "melts_at", "zero_c", 0.5f, 1.0f, 0.0f);
    assert(id > 0);
    /* A chance-level channel carries no information: rejected. */
    assert(active_learning_record_outcome(&s, id, 1, 0.5f) == -1);
    assert(active_learning_record_outcome(&s, id, 2, 0.9f) == -1);
    assert(s.outcomes == 0);
    /* Perfect channel, observed true: belief resolves high. */
    assert(active_learning_record_outcome(&s, id, 1, 1.0f) == 0);
    const ActiveLearningCandidate* c = active_learning_get(&s, id);
    assert(c && c->belief > 0.999f);
    assert(c->status == ACTIVE_LEARNING_RESOLVED);
    assert(c->trials == 1 && c->successes == 1);
    assert(c->last_realized_gain > 0.9f); /* ~1 bit from p=0.5 */
    assert(s.outcomes == 1 && s.total_realized_gain > 0.9);
    /* Resolved candidates take no further outcomes. */
    assert(active_learning_record_outcome(&s, id, 1, 1.0f) == -1);
    /* The scored gain reached curiosity's UCB policy. */
    curiosity_state* cs = curiosity_get();
    int found = 0;
    for (int i = 0; i < cs->known_count; i++) {
        if (strcmp(cs->known[i].word, "ice") == 0) {
            found = 1;
            assert(cs->known[i].total_reward > 0.9f);
        }
    }
    assert(found);

    /* Noisy channel moves belief partway, stays open. */
    int id2 = active_learning_add_candidate(
        &s, "wind", "moves", "leaves", 0.5f, 1.0f, 0.0f);
    assert(active_learning_record_outcome(&s, id2, 0, 0.75f) == 0);
    c = active_learning_get(&s, id2);
    assert(c && close_to(c->belief, 0.25f, 1e-6f));
    assert(c->status == ACTIVE_LEARNING_OPEN);
}

static void test_seed_from_knowledge_graph(void) {
    kg_cleanup();
    assert(kg_init() == 0);
    Assertion proposed = make_assertion("comet", "has", "tail",
                                        0.5f, ASSERT_PROPOSED);
    Assertion accepted = make_assertion("earth", "orbits", "sun",
                                        0.5f, ASSERT_ACCEPTED);
    Assertion retracted = make_assertion("phlogiston", "is", "real",
                                         0.5f, ASSERT_RETRACTED);
    assert(kg_assert_add(&proposed) > 0);
    /* Truth hardening: ACCEPTED only via the v2 restore path;
     * retracted via add + retract. */
    assert(kg_seed_accepted(&accepted) > 0);
    int64_t retracted_id = kg_assert_add(&retracted);
    assert(retracted_id > 0);
    assert(kg_assert_retract((uint64_t)retracted_id, "fixture") == 0);

    ActiveLearningState s;
    active_learning_init(&s);
    int added = active_learning_seed_from_knowledge_graph(
        &s, 10, 1.0f, 0.0f);
    assert(added == 1); /* only the PROPOSED claim is testable */
    const ActiveLearningCandidate* c = &s.candidates[0];
    assert(strcmp(c->subject, "comet") == 0);
    assert(c->assertion_id != 0);
    assert(close_to(c->belief, 0.5f, 1e-6f));
    /* Seeding again adds nothing: provenance dedupes. */
    assert(active_learning_seed_from_knowledge_graph(
               &s, 10, 1.0f, 0.0f) == 0);
    assert(active_learning_seed_from_knowledge_graph(
               &s, 0, 1.0f, 0.0f) == -1);
}

static void run_trials(ExperimentRunnerState* s, int id,
                       int successes, int trials) {
    for (int i = 0; i < trials; i++) {
        assert(experiment_runner_record_trial(
                   s, id, i < successes ? 1 : 0) == 0);
    }
}

static void test_runner_supported_proposed_only(void) {
    kg_cleanup();
    assert(kg_init() == 0);
    ExperimentRunnerState s;
    experiment_runner_init(&s);
    ExperimentsState ledger;
    experiments_init(&ledger);

    int id = experiment_runner_propose(
        &s, "rain_wets_ground", "rain", "causes", "wet_ground",
        "observation", 10, 20, 0.5f);
    assert(id > 0);
    /* Trials before start reject; double start rejects. */
    assert(experiment_runner_record_trial(&s, id, 1) == -1);
    assert(experiment_runner_attach_ledger(&s, id, &ledger,
                                           0.5f) == 0);
    assert(experiment_runner_attach_ledger(&s, id, &ledger,
                                           0.5f) == -1);
    assert(experiment_runner_start(&s, id) == 0);
    assert(experiment_runner_start(&s, id) == -1);
    run_trials(&s, id, 18, 20);
    /* The pre-registered bound is hard. */
    assert(experiment_runner_record_trial(&s, id, 1) == -1);
    assert(experiment_runner_conclude(&s, id, &ledger, NULL) == 0);
    const ExperimentRun* r = experiment_runner_get(&s, id);
    assert(r && r->status == EXPERIMENT_RUNNER_CONCLUDED);
    assert(r->verdict == EXPERIMENT_RUNNER_SUPPORTED);
    assert(r->wilson_low >= 0.5f);
    assert(r->assertion_id != 0);
    assert(s.assertions_proposed == 1 && s.abstentions == 0);
    /* The result is evidence, not fact: PROPOSED, never ACCEPTED. */
    Assertion stored;
    assert(kg_assert_get(r->assertion_id, &stored) == 0);
    assert(stored.status == ASSERT_PROPOSED);
    assert(strcmp(stored.subject, "rain") == 0);
    assert(strcmp(stored.predicate, "causes") == 0);
    assert(stored.source_type == SRC_LEARNING);
    /* Ledger completed with the observed rate. */
    const Experiment* e = experiments_latest(&ledger);
    assert(e && e->status == EXPERIMENT_COMPLETE);
    assert(close_to(e->candidate_score, 0.9f, 1e-6f));
    /* Concluding twice rejects. */
    assert(experiment_runner_conclude(&s, id, &ledger, NULL) == -1);
}

static void test_runner_refuted_and_inconclusive(void) {
    kg_cleanup();
    assert(kg_init() == 0);
    ExperimentRunnerState s;
    experiment_runner_init(&s);

    int refuted = experiment_runner_propose(
        &s, "coin_always_heads", "coin", "lands", "heads",
        "trial", 10, 20, 0.8f);
    assert(refuted > 0);
    assert(experiment_runner_start(&s, refuted) == 0);
    run_trials(&s, refuted, 10, 20);
    assert(experiment_runner_conclude(&s, refuted, NULL, NULL) == 0);
    const ExperimentRun* r = experiment_runner_get(&s, refuted);
    assert(r && r->verdict == EXPERIMENT_RUNNER_REFUTED);
    Assertion stored;
    assert(kg_assert_get(r->assertion_id, &stored) == 0);
    assert(stored.status == ASSERT_PROPOSED);
    assert(strcmp(stored.predicate, "NOT lands") == 0);

    /* Too few trials: inconclusive however lopsided, no assertion,
     * counted abstention — no optional stopping. */
    int early = experiment_runner_propose(
        &s, "early_stop", "dice", "rolls", "six",
        "trial", 10, 20, 0.5f);
    assert(early > 0);
    assert(experiment_runner_start(&s, early) == 0);
    run_trials(&s, early, 3, 3);
    assert(experiment_runner_conclude(&s, early, NULL, NULL) == 0);
    r = experiment_runner_get(&s, early);
    assert(r && r->verdict == EXPERIMENT_RUNNER_INCONCLUSIVE);
    assert(r->assertion_id == 0);
    assert(s.abstentions == 1);

    /* Straddling interval at full trials is also inconclusive. */
    int straddle = experiment_runner_propose(
        &s, "straddle", "coin", "lands", "tails",
        "trial", 10, 10, 0.5f);
    assert(straddle > 0);
    assert(experiment_runner_start(&s, straddle) == 0);
    run_trials(&s, straddle, 5, 10);
    assert(experiment_runner_conclude(&s, straddle, NULL, NULL) == 0);
    r = experiment_runner_get(&s, straddle);
    assert(r && r->verdict == EXPERIMENT_RUNNER_INCONCLUSIVE);
    assert(r->assertion_id == 0);
    assert(s.abstentions == 2);
    assert(s.assertions_proposed == 1);

    /* Abort writes nothing and locks the run. */
    int aborted = experiment_runner_propose(
        &s, "aborted", "x", "y", "z", "trial", 1, 5, 0.5f);
    assert(aborted > 0);
    assert(experiment_runner_abort(&s, aborted) == 0);
    assert(experiment_runner_start(&s, aborted) == -1);
    assert(experiment_runner_abort(&s, aborted) == -1);

    /* Invalid proposals reject. */
    assert(experiment_runner_propose(&s, "bad", "x", "y", "z",
                                     "trial", 0, 5, 0.5f) == -1);
    assert(experiment_runner_propose(&s, "bad", "x", "y", "z",
                                     "trial", 5, 4, 0.5f) == -1);
    assert(experiment_runner_propose(&s, "bad", "x", "y", "z",
                                     "trial", 1, 5, 1.0f) == -1);
    assert(experiment_runner_propose(
               &s, "bad", "x",
               "a_predicate_far_too_long_to_negate", "z",
               "trial", 1, 5, 0.5f) == -1);
}

static void test_candidate_to_experiment_loop(void) {
    kg_cleanup();
    assert(kg_init() == 0);
    ActiveLearningState al;
    active_learning_init(&al);
    ExperimentRunnerState s;
    experiment_runner_init(&s);
    int cand = active_learning_add_candidate(
        &al, "seed", "needs", "water", 0.5f, 1.0f, 0.0f);
    assert(cand > 0);
    int run = experiment_runner_propose_from_candidate(
        &s, &al, cand, "seed_needs_water", "trial", 10, 20, 0.5f);
    assert(run > 0);
    const ActiveLearningCandidate* c = active_learning_get(&al, cand);
    assert(c && c->status == ACTIVE_LEARNING_SELECTED);
    /* A selected candidate cannot seed a second experiment. */
    assert(experiment_runner_propose_from_candidate(
               &s, &al, cand, "again", "trial", 10, 20, 0.5f) == -1);
    assert(experiment_runner_start(&s, run) == 0);
    run_trials(&s, run, 19, 20);
    assert(experiment_runner_conclude(&s, run, NULL, &al) == 0);
    /* Outcome folded back: belief moved toward true. */
    c = active_learning_get(&al, cand);
    assert(c && c->belief > 0.5f && c->trials == 1);
    assert(al.outcomes == 1);
}

static void test_wilson_interval(void) {
    float low = -1.0f;
    float high = -1.0f;
    assert(experiment_runner_wilson_interval(50, 100,
                                             &low, &high) == 0);
    assert(low > 0.39f && low < 0.41f);
    assert(high > 0.59f && high < 0.61f);
    assert(experiment_runner_wilson_interval(0, 0, &low, &high) == -1);
    assert(experiment_runner_wilson_interval(11, 10, &low, &high) == -1);
    assert(experiment_runner_wilson_interval(5, 10, NULL, &high) == -1);
}

static void test_handlers(void) {
    active_learning_init(active_learning_module_state());
    experiment_runner_init(experiment_runner_module_state());
    kg_cleanup();
    assert(kg_init() == 0);

    Message msg;
    memset(&msg, 0, sizeof(msg));
    ActiveLearningCommandMsg cmd;
    memset(&cmd, 0, sizeof(cmd));
    cmd.magic = ACTIVE_LEARNING_COMMAND_MAGIC;
    cmd.op = ACTIVE_LEARNING_OP_ADD;
    strcpy(cmd.subject, "frost");
    strcpy(cmd.predicate, "forms");
    strcpy(cmd.object, "crystals");
    cmd.belief = 0.5f;
    cmd.value = 1.0f;
    cmd.cost = 0.0f;
    msg.type = MSG_REQUEST;
    msg.size = sizeof(cmd);
    memcpy(msg.data, &cmd, sizeof(cmd));
    assert(active_learning_handle_message(&msg) == 0);
    assert(active_learning_module_state()->candidate_count == 1);

    /* Remote origin rejects untouched. */
    msg.is_remote = 1;
    assert(active_learning_handle_message(&msg) == -1);
    assert(active_learning_module_state()->candidate_count == 1);
    msg.is_remote = 0;

    /* Bad magic and wrong type reject. */
    cmd.magic = 0;
    memcpy(msg.data, &cmd, sizeof(cmd));
    assert(active_learning_handle_message(&msg) == -1);
    cmd.magic = ACTIVE_LEARNING_COMMAND_MAGIC;
    cmd.op = ACTIVE_LEARNING_OP_SELECT;
    cmd.min_score = 0.0f;
    cmd.budget_cost = 10.0f;
    memcpy(msg.data, &cmd, sizeof(cmd));
    msg.type = MSG_NOTIFY;
    assert(active_learning_handle_message(&msg) == -1);
    msg.type = MSG_REQUEST;
    assert(active_learning_handle_message(&msg) == 0);
    assert(active_learning_module_state()->last_selected_id == 1);

    /* Runner lifecycle by message. */
    int run = experiment_runner_propose(
        experiment_runner_module_state(), "frost_crystals",
        "frost", "forms", "crystals", "observation", 2, 4, 0.5f);
    assert(run > 0);
    ExperimentRunnerCommandMsg rcmd;
    memset(&rcmd, 0, sizeof(rcmd));
    rcmd.magic = EXPERIMENT_RUNNER_COMMAND_MAGIC;
    rcmd.run_id = run;
    Message rmsg;
    memset(&rmsg, 0, sizeof(rmsg));
    rmsg.type = MSG_REQUEST;
    rmsg.size = sizeof(rcmd);
    rcmd.op = EXPERIMENT_RUNNER_OP_TRIAL;
    rcmd.success = 1;
    memcpy(rmsg.data, &rcmd, sizeof(rcmd));
    assert(experiment_runner_handle_message(&rmsg) == -1);
    rcmd.op = EXPERIMENT_RUNNER_OP_START;
    memcpy(rmsg.data, &rcmd, sizeof(rcmd));
    assert(experiment_runner_handle_message(&rmsg) == 0);
    rcmd.op = EXPERIMENT_RUNNER_OP_TRIAL;
    memcpy(rmsg.data, &rcmd, sizeof(rcmd));
    assert(experiment_runner_handle_message(&rmsg) == 0);
    assert(experiment_runner_handle_message(&rmsg) == 0);
    assert(experiment_runner_handle_message(&rmsg) == 0);
    assert(experiment_runner_handle_message(&rmsg) == 0);
    assert(experiment_runner_handle_message(&rmsg) == -1);
    rcmd.op = EXPERIMENT_RUNNER_OP_CONCLUDE;
    memcpy(rmsg.data, &rcmd, sizeof(rcmd));
    rmsg.is_remote = 1;
    assert(experiment_runner_handle_message(&rmsg) == -1);
    rmsg.is_remote = 0;
    assert(experiment_runner_handle_message(&rmsg) == 0);
    const ExperimentRun* r = experiment_runner_get(
        experiment_runner_module_state(), run);
    assert(r && r->verdict == EXPERIMENT_RUNNER_SUPPORTED);
    assert(r->assertion_id != 0);
}

int main(void) {
    test_entropy_and_ranking();
    test_select_and_abstain();
    test_outcome_bayes_and_curiosity();
    test_seed_from_knowledge_graph();
    test_runner_supported_proposed_only();
    test_runner_refuted_and_inconclusive();
    test_candidate_to_experiment_loop();
    test_wilson_interval();
    test_handlers();
    printf("test_active_learning: OK\n");
    return 0;
}
