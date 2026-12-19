/* Dummy-handler tranche 41: evolution-cluster handler
 * contracts. Accept records exactly; unknown types and
 * malformed payloads reject (-1) with state untouched;
 * nothing fabricates a concept, confusion, mutation,
 * readiness, or proposal, and nothing trains, clarifies,
 * mutates, spawns, tests, promotes, or approves by
 * message. */
#include "ai.h"
#include "confusion.h"
#include "mutation.h"
#include "mutations.h"
#include "spawn.h"
#include "self_improvement_proposal.h"
#include "port.h"

#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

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

static void test_ai(void) {
    assert(sizeof(AIReportMsg) <= MAX_MESSAGE_SIZE);
    AIState* ai = ai_module_state();
    ai_init(ai);
    ai_init(NULL);
    assert(ai->input_layer.neuron_count == MAX_INPUTS);
    assert(ai->hidden_layer.neuron_count == MAX_HIDDEN);
    assert(ai->output_layer.neuron_count == MAX_OUTPUTS);
    /* No rand() weights; neutral seeds preserved exactly. */
    assert(ai->hidden_layer.neurons[0].weights[0] == 0.0f);
    assert(ai->output_layer.neurons[0].hidden_weights[0] == 0.0f);
    assert(ai->total_error == 0.0f);
    assert(ai->curiosity == 0.5f && ai->confidence == 0.5f);
    assert(ai->training_iterations == 0 && ai->last_self_check == 0);
    assert(ai->concept_count == 0 && ai->memory_count == 0);

    AIReportMsg good;
    memset(&good, 0, sizeof(good));
    strcpy(good.concept, "gravity");
    good.strength = 0.75f;
    good.usage_count = 3;
    good.last_used = 1234;
    good.training_iterations = 10;
    good.total_error = 0.25f;
    good.memory_count = 0;
    good.concept_count = 1;
    good.improvement_count = 0;
    good.curiosity = 0.6f;
    good.confidence = 0.7f;
    good.last_self_check = 5678;
    Message msg = notify(&good, sizeof(good));
    assert(ai_handle_message(&msg) == 0);
    assert(ai->concept_count == 1);
    assert(strcmp(ai->concepts[0].concept, "gravity") == 0);
    assert(ai->concepts[0].strength == 0.75f);
    assert(ai->concepts[0].usage_count == 3);
    assert(ai->training_iterations == 10);
    assert(ai->total_error == 0.25f && ai->confidence == 0.7f);

    /* Duplicate, bad totals, unreported-poison values, and
     * unpadded text reject untouched. */
    assert(ai_handle_message(&msg) == -1);
    AIReportMsg bad = good;
    strcpy(bad.concept, "orbit");
    bad.concept_count = 1;
    msg = notify(&bad, sizeof(bad));
    assert(ai_handle_message(&msg) == -1);
    bad = good;
    strcpy(bad.concept, "orbit");
    bad.concept_count = 2;
    bad.total_error = -1.0f;
    msg = notify(&bad, sizeof(bad));
    assert(ai_handle_message(&msg) == -1);
    bad.total_error = NAN;
    msg = notify(&bad, sizeof(bad));
    assert(ai_handle_message(&msg) == -1);
    bad.total_error = 0.1f;
    bad.confidence = 1.5f;
    msg = notify(&bad, sizeof(bad));
    assert(ai_handle_message(&msg) == -1);
    bad.confidence = 0.5f;
    bad.memory_count = 1;
    msg = notify(&bad, sizeof(bad));
    assert(ai_handle_message(&msg) == -1);
    bad.memory_count = 0;
    bad.concept[10] = 'x';
    msg = notify(&bad, sizeof(bad));
    assert(ai_handle_message(&msg) == -1);
    assert(ai->concept_count == 1 && ai->total_error == 0.25f);
    reject_all_types(ai_handle_message, &good, sizeof(good));

    /* Totals-only report. */
    AIReportMsg totals;
    memset(&totals, 0, sizeof(totals));
    totals.strength = -1.0f;
    totals.training_iterations = 11;
    totals.total_error = 0.2f;
    totals.concept_count = 1;
    totals.curiosity = 0.6f;
    totals.confidence = 0.7f;
    msg = notify(&totals, sizeof(totals));
    assert(ai_handle_message(&msg) == 0);
    assert(ai->training_iterations == 11 && ai->concept_count == 1);
    totals.strength = 0.5f;
    msg = notify(&totals, sizeof(totals));
    assert(ai_handle_message(&msg) == -1);

    /* Explicit APIs: exact text, no truncation, NULL pins. */
    ai_remember(ai, "key", "value");
    assert(ai->memory_count == 1);
    assert(strcmp(ai_recall(ai, "key"), "value") == 0);
    assert(ai_recall(ai, "missing") == NULL);
    assert(ai_recall(NULL, "key") == NULL);
    char long_key[80];
    memset(long_key, 'k', sizeof(long_key) - 1);
    long_key[sizeof(long_key) - 1] = '\0';
    ai_remember(ai, long_key, "v");
    assert(ai->memory_count == 1);
    ai_add_concept(ai, long_key);
    assert(ai->concept_count == 1);
    ai_use_concept(ai, "gravity");
    assert(ai->concepts[0].usage_count == 4);

    /* Forward/backward explicit math; NULL/non-finite no-op. */
    ai_forward(NULL);
    ai_backward(ai, NULL);
    float target[MAX_OUTPUTS] = {0.5f, 0.5f, 0.5f, 0.5f,
                                 0.5f, 0.5f, 0.5f, 0.5f};
    ai_forward(ai);
    assert(ai->output_layer.neurons[0].activation == 0.5f);
    ai_backward(ai, target);
    assert(ai->total_error == 0.0f);
    target[0] = NAN;
    ai->total_error = 0.25f;
    ai_backward(ai, target);
    assert(ai->total_error == 0.25f);

    /* Observations/hypotheses: exact antecedent only. */
    ai_init(ai);
    ai_observe(ai, "sky blue");
    ai_observe(ai, "sky blue");
    ai_observe(ai, "sky blue");
    const char* prediction = ai_predict(ai, "sky");
    assert(prediction != NULL);
    assert(strncmp(prediction, "blue", 4) == 0);
    assert(ai_predict(ai, "skyline") == NULL);
    assert(ai_predict(ai, NULL) == NULL);
    ai_observe(ai, "one two three four five");
    assert(ai_predict(ai, "one") == NULL);

    for (int i = 0; i < 200; i++) ai_run(ai);
    assert(ai->training_iterations == 0);
    assert(ai->curiosity == 0.5f && ai->confidence == 0.5f);
    ai_cleanup(ai);
    assert(ai->concept_count == 0 && ai->total_error == 0.0f);
}

static void test_confusion(void) {
    assert(sizeof(ConfusionReportMsg) <= MAX_MESSAGE_SIZE);
    ConfusionState* c = confusion_module_state();
    confusion_init(c);
    confusion_init(NULL);
    assert(c->confusion_level == -1.0f);
    assert(c->clarity_threshold == -1.0f);
    assert(c->last_clarification == 0 && c->need_input == 0);
    assert(confusion_get_level(NULL) == 0.0f);
    assert(confusion_get_level(c) == -1.0f);
    confusion_resolve(c);
    assert(c->confusion_level == -1.0f);

    ConfusionReportMsg good = {0.8f, 0.7f, 2, 1, 1234};
    Message msg = notify(&good, sizeof(good));
    assert(confusion_handle_message(&msg) == 0);
    assert(c->confusion_level == 0.8f && c->need_input == 1);
    assert(c->ambiguous_count == 2 && c->last_clarification == 1234);

    ConfusionReportMsg bad = good;
    bad.confusion_level = 1.5f;
    msg = notify(&bad, sizeof(bad));
    assert(confusion_handle_message(&msg) == -1);
    bad = good;
    bad.need_input = 2;
    msg = notify(&bad, sizeof(bad));
    assert(confusion_handle_message(&msg) == -1);
    bad = good;
    bad.confusion_level = -1.0f;
    msg = notify(&bad, sizeof(bad));
    assert(confusion_handle_message(&msg) == -1);
    bad = good;
    bad.clarity_threshold = NAN;
    msg = notify(&bad, sizeof(bad));
    assert(confusion_handle_message(&msg) == -1);
    assert(c->confusion_level == 0.8f && c->need_input == 1);
    reject_all_types(confusion_handle_message, &good, sizeof(good));

    confusion_resolve(c);
    assert(c->confusion_level == 0.4f);
    assert(c->ambiguous_count == 0 && c->need_input == 0);
    assert(c->last_clarification > 1234);
    for (int i = 0; i < 200; i++) confusion_run(c);
    assert(c->confusion_level == 0.4f);
    confusion_cleanup(c);
    assert(c->confusion_level == -1.0f);
}

static void test_mutation(void) {
    assert(sizeof(MutationReportMsg) <= MAX_MESSAGE_SIZE);
    MutationState* ms = mutation_module_state();
    mutation_init(ms);
    mutation_init(NULL);
    assert(mutation_descriptor(ms) == NULL);
    assert(mutation_descriptor(NULL) == NULL);

    MutationReportMsg good;
    memset(&good, 0, sizeof(good));
    good.id = 7;
    strcpy(good.target, "reasoning");
    strcpy(good.operation, "tune");
    strcpy(good.rationale, "measured gain");
    good.risk = 0.3f;
    good.approved = 0;
    Message msg = notify(&good, sizeof(good));
    assert(mutation_handle_message(&msg) == 0);
    const MutationDescriptor* d = mutation_descriptor(ms);
    assert(d != NULL && d->id == 7 && d->approved == 0);
    assert(strcmp(d->target, "reasoning") == 0);

    /* Approval by message and duplicate id reject. */
    MutationReportMsg bad = good;
    bad.id = 8;
    bad.approved = 1;
    msg = notify(&bad, sizeof(bad));
    assert(mutation_handle_message(&msg) == -1);
    assert(mutation_descriptor(ms)->id == 7);
    assert(mutation_descriptor(ms)->approved == 0);
    msg = notify(&good, sizeof(good));
    assert(mutation_handle_message(&msg) == -1);
    bad = good;
    bad.id = 8;
    bad.risk = 2.0f;
    msg = notify(&bad, sizeof(bad));
    assert(mutation_handle_message(&msg) == -1);
    reject_all_types(mutation_handle_message, &good, sizeof(good));

    /* Totals-only assertion must match exactly. */
    MutationReportMsg totals;
    memset(&totals, 0, sizeof(totals));
    totals.id = 7;
    totals.risk = 0.3f;
    totals.approved = 0;
    msg = notify(&totals, sizeof(totals));
    assert(mutation_handle_message(&msg) == 0);
    totals.risk = 0.4f;
    msg = notify(&totals, sizeof(totals));
    assert(mutation_handle_message(&msg) == -1);

    /* Explicit approval/risk; define resets both. */
    mutation_set_approved(ms, 2);
    assert(mutation_descriptor(ms)->approved == 0);
    mutation_set_approved(ms, 1);
    assert(mutation_descriptor(ms)->approved == 1);
    mutation_set_risk(ms, NAN);
    assert(mutation_descriptor(ms)->risk == 0.3f);
    mutation_define(ms, 9, "memory", "prune", "stale");
    d = mutation_descriptor(ms);
    assert(d->id == 9 && d->approved == 0 && d->risk == -1.0f);
    char long_text[200];
    memset(long_text, 'x', sizeof(long_text) - 1);
    long_text[sizeof(long_text) - 1] = '\0';
    mutation_define(ms, 10, long_text, "op", "why");
    assert(mutation_descriptor(ms)->id == 9);
    for (int i = 0; i < 200; i++) mutation_run(ms);
    assert(mutation_descriptor(ms)->id == 9);
    mutation_cleanup(ms);
    assert(mutation_descriptor(ms) == NULL);
}

static void test_mutations(void) {
    assert(sizeof(MutationsReportMsg) <= MAX_MESSAGE_SIZE);
    MutationsState* ms = mutations_module_state();
    mutations_init(ms);
    mutations_init(NULL);
    assert(mutations_count(ms) == 0);
    assert(mutations_count(NULL) == 0);
    assert(ms->next_id == 1 && ms->approved_count == 0);

    MutationsReportMsg good;
    memset(&good, 0, sizeof(good));
    good.id = 5;
    strcpy(good.target, "reasoning");
    strcpy(good.operation, "tune");
    strcpy(good.rationale, "measured gain");
    good.risk = -1.0f;
    good.approved = 0;
    good.approved_count = 0;
    good.next_id = 6;
    Message msg = notify(&good, sizeof(good));
    assert(mutations_handle_message(&msg) == 0);
    assert(ms->mutation_count == 1 && ms->next_id == 6);
    assert(ms->entries[0].approved == 0);

    /* Duplicate, approval-by-message, bad totals reject. */
    assert(mutations_handle_message(&msg) == -1);
    MutationsReportMsg bad = good;
    bad.id = 6;
    strcpy(bad.target, "memory");
    bad.approved = 1;
    bad.next_id = 7;
    msg = notify(&bad, sizeof(bad));
    assert(mutations_handle_message(&msg) == -1);
    bad.approved = 0;
    bad.approved_count = 1;
    msg = notify(&bad, sizeof(bad));
    assert(mutations_handle_message(&msg) == -1);
    assert(ms->mutation_count == 1 && ms->approved_count == 0);
    reject_all_types(mutations_handle_message, &good, sizeof(good));

    /* Totals-only assertion. */
    MutationsReportMsg totals;
    memset(&totals, 0, sizeof(totals));
    totals.risk = -1.0f;
    totals.approved_count = 0;
    totals.next_id = 6;
    msg = notify(&totals, sizeof(totals));
    assert(mutations_handle_message(&msg) == 0);
    totals.next_id = 7;
    msg = notify(&totals, sizeof(totals));
    assert(mutations_handle_message(&msg) == -1);

    /* Explicit add assigns ids, maintains approved_count. */
    MutationDescriptor d;
    memset(&d, 0, sizeof(d));
    strcpy(d.target, "memory");
    strcpy(d.operation, "prune");
    strcpy(d.rationale, "stale");
    d.risk = 0.2f;
    d.approved = 1;
    assert(mutations_add(ms, &d) == 1);
    assert(ms->entries[1].id == 6);
    assert(ms->approved_count == 1 && ms->next_id == 7);
    assert(mutations_add(ms, &d) == -1);
    assert(mutations_set_approved(ms, 5, 1) == 0);
    assert(ms->approved_count == 2);
    assert(mutations_set_approved(ms, 5, 2) == -1);
    assert(mutations_set_approved(ms, 999, 1) == -1);
    for (int i = 0; i < 200; i++) mutations_run(ms);
    assert(ms->mutation_count == 2 && ms->approved_count == 2);
    mutations_cleanup(ms);
    assert(ms->mutation_count == 0 && ms->next_id == 1);
}

static void test_spawn(void) {
    assert(sizeof(SpawnReportMsg) <= MAX_MESSAGE_SIZE);
    SpawnState* s = spawn_module_state();
    spawn_init(s);
    spawn_init(NULL);
    assert(s->energy == -1.0f && s->maturity == -1.0f);
    assert(s->spawn_ready == 0 && s->generation_count == 0);
    assert(spawn_get_maturity(NULL) == 0.0f);
    assert(spawn_attempt(s) == 0);
    assert(spawn_attempt(NULL) == 0);

    SpawnReportMsg good = {0.9f, 0.85f, 1, 1234, 2};
    Message msg = notify(&good, sizeof(good));
    assert(spawn_handle_message(&msg) == 0);
    assert(s->energy == 0.9f && s->spawn_ready == 1);
    assert(s->generation_count == 2);
    /* Message alone spawned nothing. */
    assert(s->generation_count == 2 && s->spawn_ready == 1);

    SpawnReportMsg bad = good;
    bad.energy = 1.5f;
    msg = notify(&bad, sizeof(bad));
    assert(spawn_handle_message(&msg) == -1);
    bad = good;
    bad.maturity = -1.0f;
    msg = notify(&bad, sizeof(bad));
    assert(spawn_handle_message(&msg) == -1);
    bad = good;
    bad.spawn_ready = 2;
    msg = notify(&bad, sizeof(bad));
    assert(spawn_handle_message(&msg) == -1);
    assert(s->energy == 0.9f && s->spawn_ready == 1);
    reject_all_types(spawn_handle_message, &good, sizeof(good));

    assert(spawn_attempt(s) == 1);
    assert(s->generation_count == 3);
    assert(s->energy > 0.39f && s->energy < 0.41f);
    assert(s->spawn_ready == 0);
    assert(s->maturity == -1.0f);
    assert(spawn_attempt(s) == 0);
    for (int i = 0; i < 200; i++) spawn_run(s);
    assert(s->energy > 0.39f && s->energy < 0.41f);
    assert(s->generation_count == 3);
    spawn_cleanup(s);
    assert(s->energy == -1.0f && s->generation_count == 0);
}

static void test_self_improvement_proposal(void) {
    assert(sizeof(SelfImprovementProposalReportMsg) <=
           MAX_MESSAGE_SIZE);
    SelfImprovementProposalState* sp =
        self_improvement_proposal_module_state();
    self_improvement_proposal_init(sp);
    self_improvement_proposal_init(NULL);
    assert(sp->proposal_count == 0 && sp->next_id == 1);
    assert(self_improvement_proposal_latest(sp) == NULL);
    assert(self_improvement_proposal_descendant_count(sp, 999) == -1);

    SelfImprovementProposalReportMsg good;
    memset(&good, 0, sizeof(good));
    strcpy(good.target_module, "reasoning");
    strcpy(good.change_type, "optimize");
    strcpy(good.rationale, "measured headroom");
    good.expected_gain = 0.2f;
    good.risk = 0.1f;
    good.baseline_score = -1.0f;
    good.candidate_score = -1.0f;
    good.parent_id = 0;
    good.status = SELF_IMPROVEMENT_PENDING;
    good.result_recorded = 0;
    good.proposal_count = 1;
    good.next_id = 2;
    Message msg = notify(&good, sizeof(good));
    assert(self_improvement_proposal_handle_message(&msg) == 0);
    assert(sp->proposal_count == 1 && sp->next_id == 2);
    const SelfImprovementProposal* p =
        self_improvement_proposal_get(sp, 1);
    assert(p != NULL && p->status == SELF_IMPROVEMENT_PENDING);
    assert(p->baseline_score == -1.0f && p->result_recorded == 0);

    /* Later status, recorded result, bad totals reject. */
    SelfImprovementProposalReportMsg bad = good;
    bad.proposal_count = 2;
    bad.next_id = 3;
    bad.status = SELF_IMPROVEMENT_ACCEPTED;
    msg = notify(&bad, sizeof(bad));
    assert(self_improvement_proposal_handle_message(&msg) == -1);
    bad.status = SELF_IMPROVEMENT_PENDING;
    bad.result_recorded = 1;
    msg = notify(&bad, sizeof(bad));
    assert(self_improvement_proposal_handle_message(&msg) == -1);
    bad.result_recorded = 0;
    bad.baseline_score = 0.5f;
    msg = notify(&bad, sizeof(bad));
    assert(self_improvement_proposal_handle_message(&msg) == -1);
    bad.baseline_score = -1.0f;
    bad.proposal_count = 5;
    msg = notify(&bad, sizeof(bad));
    assert(self_improvement_proposal_handle_message(&msg) == -1);
    assert(sp->proposal_count == 1);
    reject_all_types(self_improvement_proposal_handle_message,
                     &good, sizeof(good));

    /* Totals-only assertion. */
    SelfImprovementProposalReportMsg totals;
    memset(&totals, 0, sizeof(totals));
    totals.expected_gain = -1.0f;
    totals.risk = -1.0f;
    totals.baseline_score = -1.0f;
    totals.candidate_score = -1.0f;
    totals.proposal_count = 1;
    totals.next_id = 2;
    msg = notify(&totals, sizeof(totals));
    assert(self_improvement_proposal_handle_message(&msg) == 0);
    totals.next_id = 3;
    msg = notify(&totals, sizeof(totals));
    assert(self_improvement_proposal_handle_message(&msg) == -1);

    /* Explicit gated flow preserved; truncation refuses. */
    char long_text[200];
    memset(long_text, 'x', sizeof(long_text) - 1);
    long_text[sizeof(long_text) - 1] = '\0';
    assert(self_improvement_proposal_add(sp, long_text, "op",
                                         "why", 0.1f, 0.1f) == -1);
    assert(sp->proposal_count == 1);
    assert(self_improvement_proposal_begin(sp, 1) == 0);
    assert(self_improvement_proposal_approve(sp, 1, 1) == -1);
    assert(self_improvement_proposal_record_result(
               sp, 1, 0.5f, 0.7f, 0.05f) == 1);
    assert(self_improvement_proposal_request_promotion(sp, 1) == 0);
    assert(self_improvement_proposal_approve(sp, 1, 0) == -1);
    assert(self_improvement_proposal_approve(sp, 1, 1) == 0);
    assert(self_improvement_proposal_get(sp, 1)->status ==
           SELF_IMPROVEMENT_ACCEPTED);
    for (int i = 0; i < 200; i++) {
        self_improvement_proposal_run(sp);
    }
    assert(sp->proposal_count == 1);
    self_improvement_proposal_cleanup(sp);
    assert(sp->proposal_count == 0 && sp->next_id == 1);
}

int main(void) {
    test_ai();
    test_confusion();
    test_mutation();
    test_mutations();
    test_spawn();
    test_self_improvement_proposal();
    printf("evolution handler tests passed\n");
    return 0;
}
