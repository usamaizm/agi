/* Dummy-handler tranche 37: model-cluster handler
 * contracts. Accept records exactly; unknown types and
 * malformed payloads reject (-1) with state untouched;
 * nothing fabricates a belief, premise, node, entity,
 * metric, or signal, and nothing is believed, premised,
 * activated, observed, evaluated, or propagated by
 * message. */
#include "self.h"
#include "logic.h"
#include "neural.h"
#include "world_model.h"
#include "evaluator.h"
#include "propagation.h"
#include "port.h"

#include <assert.h>
#include <math.h>
#include <stdint.h>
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

static void test_self(void) {
    assert(sizeof(SelfReportMsg) <= MAX_MESSAGE_SIZE);
    SelfState* s = self_module_state();
    self_init(s);
    assert(s->belief_count == 0 && s->narrative_count == 0);
    assert(s->self_esteem == -1.0f);
    assert(s->identity_coherence == -1.0f);
    assert(s->self_name[0] == '\0' && s->last_reflection == 0);
    assert(self_get_coherence(NULL) == -1.0f);
    assert(self_get_name(NULL) == NULL);

    SelfReportMsg good;
    memset(&good, 0, sizeof(good));
    strcpy(good.belief, "i am learning");
    good.confidence = 0.75f;
    good.formed = 1700000000;
    good.times_reinforced = 3;
    strcpy(good.self_name, "agi");
    good.self_esteem = 0.6f;
    good.identity_coherence = -1.0f;
    good.last_reflection = 1700000100;
    Message msg = notify(&good, sizeof(good));
    assert(self_handle_message(&msg) == 0);
    assert(s->belief_count == 1);
    assert(strcmp(s->beliefs[0].belief, "i am learning") == 0);
    assert(s->beliefs[0].confidence == 0.75f);
    assert(s->beliefs[0].formed == 1700000000);
    assert(s->beliefs[0].times_reinforced == 3);
    assert(strcmp(s->self_name, "agi") == 0);
    assert(s->self_esteem == 0.6f);
    assert(s->identity_coherence == -1.0f);
    assert(s->last_reflection == 1700000100);
    assert(s->narrative_count == 0);
    /* Duplicate rejects instead of averaging confidence. */
    assert(self_handle_message(&msg) == -1);
    assert(s->belief_count == 1);
    assert(s->beliefs[0].confidence == 0.75f);

    SelfReportMsg bad = good;
    strcpy(bad.belief, "other");
    bad.confidence = 1.5f;
    msg = notify(&bad, sizeof(bad));
    assert(self_handle_message(&msg) == -1);
    bad = good;
    strcpy(bad.belief, "other");
    bad.times_reinforced = 0;
    msg = notify(&bad, sizeof(bad));
    assert(self_handle_message(&msg) == -1);
    bad = good;
    strcpy(bad.belief, "other");
    bad.self_esteem = NAN;
    msg = notify(&bad, sizeof(bad));
    assert(self_handle_message(&msg) == -1);
    bad = good;
    bad.belief[10] = '\0';
    bad.belief[11] = 'x'; /* nonzero past the NUL */
    msg = notify(&bad, sizeof(bad));
    assert(self_handle_message(&msg) == -1);
    assert(s->belief_count == 1 && s->self_esteem == 0.6f);
    reject_all_types(self_handle_message, &good, sizeof(good));

    /* Totals-only report: zero belief descriptor. */
    SelfReportMsg totals;
    memset(&totals, 0, sizeof(totals));
    strcpy(totals.self_name, "agi");
    totals.self_esteem = 0.7f;
    totals.identity_coherence = 0.8f;
    totals.last_reflection = 1700000200;
    msg = notify(&totals, sizeof(totals));
    assert(self_handle_message(&msg) == 0);
    assert(s->belief_count == 1 && s->self_esteem == 0.7f);
    assert(self_get_coherence(s) == 0.8f);
    totals.confidence = 0.5f; /* incoherent zero descriptor */
    msg = notify(&totals, sizeof(totals));
    assert(self_handle_message(&msg) == -1);
    assert(s->self_esteem == 0.7f);

    assert(self_add_belief(s, "i can improve", 0.5f) == 1);
    assert(self_add_belief(s, "i can improve", 0.9f) == -1);
    assert(s->beliefs[1].confidence == 0.5f);
    assert(self_add_belief(s, "", 0.5f) == -1);
    assert(self_add_belief(s, "x", -0.1f) == -1);
    assert(self_add_belief(NULL, "x", 0.5f) == -1);
    char long_belief[80];
    memset(long_belief, 'b', sizeof(long_belief) - 1);
    long_belief[sizeof(long_belief) - 1] = '\0';
    assert(self_add_belief(s, long_belief, 0.5f) == -1);
    assert(s->belief_count == 2);

    assert(self_add_narrative(s, "first reflection", -0.5f) == 0);
    assert(s->narrative_count == 1);
    assert(s->narratives[0].impact == -0.5f);
    assert(s->self_esteem == 0.7f); /* no esteem formula */
    assert(self_add_narrative(s, "x", 2.0f) == -1);
    assert(self_add_narrative(s, "", 0.0f) == -1);

    self_set_name(s, "new name");
    assert(strcmp(self_get_name(s), "new name") == 0);
    char long_name[40];
    memset(long_name, 'n', sizeof(long_name) - 1);
    long_name[sizeof(long_name) - 1] = '\0';
    self_set_name(s, long_name);
    assert(strcmp(self_get_name(s), "new name") == 0);
    self_set_name(s, "");
    assert(self_get_name(s)[0] == '\0');
    self_set_name(NULL, "x");

    for (int i = 0; i < 200; i++) self_run(s);
    assert(s->belief_count == 2 && s->identity_coherence == 0.8f);
    self_cleanup(s);
    assert(s->belief_count == 0 && s->self_esteem == -1.0f);
    self_init(NULL);
    self_run(NULL);
}

static void test_logic(void) {
    assert(sizeof(LogicReportMsg) <= MAX_MESSAGE_SIZE);
    LogicState* l = logic_module_state();
    logic_init(l);
    assert(l->premise_count == 0 && l->syllogism_count == 0);
    assert(l->logical_consistency == -1.0f);
    assert(logic_get_consistency(NULL) == -1.0f);

    LogicReportMsg good;
    memset(&good, 0, sizeof(good));
    strcpy(good.premise, "all men are mortal");
    good.truth_value = 0.9f;
    good.asserted = 1700000000;
    good.logical_consistency = 0.85f;
    good.last_reasoning = 1700000100;
    Message msg = notify(&good, sizeof(good));
    assert(logic_handle_message(&msg) == 0);
    assert(l->premise_count == 1);
    assert(strcmp(l->premises[0].premise, "all men are mortal") == 0);
    assert(l->premises[0].truth_value == 0.9f);
    assert(l->premises[0].asserted == 1700000000);
    assert(l->logical_consistency == 0.85f);
    assert(l->last_reasoning == 1700000100);
    assert(l->syllogism_count == 0 && l->fallacy_count == 0);
    assert(logic_handle_message(&msg) == -1); /* duplicate */
    assert(l->premise_count == 1);

    LogicReportMsg bad = good;
    strcpy(bad.premise, "other");
    bad.truth_value = NAN;
    msg = notify(&bad, sizeof(bad));
    assert(logic_handle_message(&msg) == -1);
    bad = good;
    strcpy(bad.premise, "other");
    bad.logical_consistency = 2.0f;
    msg = notify(&bad, sizeof(bad));
    assert(logic_handle_message(&msg) == -1);
    assert(l->premise_count == 1 && l->logical_consistency == 0.85f);
    reject_all_types(logic_handle_message, &good, sizeof(good));

    LogicReportMsg totals;
    memset(&totals, 0, sizeof(totals));
    totals.logical_consistency = -1.0f;
    totals.last_reasoning = 1700000200;
    msg = notify(&totals, sizeof(totals));
    assert(logic_handle_message(&msg) == 0);
    assert(l->premise_count == 1);
    assert(l->logical_consistency == -1.0f);
    totals.truth_value = 0.5f;
    msg = notify(&totals, sizeof(totals));
    assert(logic_handle_message(&msg) == -1);

    assert(logic_add_premise(l, "socrates is a man", 1.0f) == 1);
    assert(logic_add_premise(l, "socrates is a man", 0.1f) == -1);
    assert(l->premises[1].truth_value == 1.0f);
    assert(logic_add_premise(l, "", 0.5f) == -1);
    assert(logic_add_premise(l, "x", 1.5f) == -1);

    assert(logic_form_syllogism(l, "socrates is mortal") == 0);
    assert(l->syllogism_count == 1);
    assert(l->syllogisms[0].premise_count == 2);
    assert(l->syllogisms[0].confidence == (0.9f + 1.0f) / 2.0f);
    assert(l->syllogisms[0].validity == LOGIC_UNDETERMINED);
    /* Confidence invents no validity. */
    assert(logic_validate(l, 0) == LOGIC_UNDETERMINED);
    assert(logic_validate(l, 5) == LOGIC_UNDETERMINED);
    assert(logic_validate(NULL, 0) == LOGIC_UNDETERMINED);
    assert(logic_form_syllogism(l, "socrates is mortal") == -1);

    assert(logic_detect_fallacy(l, "straw man") == 0);
    assert(logic_detect_fallacy(l, "straw man") == 0);
    assert(l->fallacies[0].detected_count == 2);
    assert(logic_detect_fallacy(l, "") == -1);

    /* Inference is refused and records nothing. */
    assert(logic_infer(l, "rain", "wet") == -1);
    assert(l->premise_count == 2 && l->syllogism_count == 1);

    for (int i = 0; i < 200; i++) logic_run(l);
    assert(l->logical_consistency == -1.0f);
    assert(l->syllogism_count == 1);
    logic_cleanup(l);
    assert(l->premise_count == 0 && l->syllogism_count == 0);
    assert(logic_form_syllogism(l, "nothing") == -1);
    logic_init(NULL);
    logic_run(NULL);
}

static void test_neural(void) {
    assert(sizeof(NeuralReportMsg) <= MAX_MESSAGE_SIZE);
    NeuralState* ns = neural_module_state();
    neural_init(ns);
    assert(ns->node_count == 0 && ns->connection_count == 0);
    assert(ns->last_total_activation == 0.0f);
    assert(neural_total_activation(ns) == 0.0f);
    assert(neural_total_activation(NULL) == -1.0f);

    NeuralReportMsg good;
    memset(&good, 0, sizeof(good));
    strcpy(good.name, "input_a");
    good.activation = 0.25f;
    good.bias = -0.5f;
    good.active = 1;
    Message msg = notify(&good, sizeof(good));
    assert(neural_handle_message(&msg) == 0);
    assert(ns->node_count == 1);
    assert(strcmp(ns->nodes[0].name, "input_a") == 0);
    assert(ns->nodes[0].activation == 0.25f);
    assert(ns->nodes[0].bias == -0.5f && ns->nodes[0].active == 1);
    assert(ns->last_total_activation == 0.25f);
    assert(ns->connection_count == 0);
    assert(neural_handle_message(&msg) == -1); /* duplicate */

    NeuralReportMsg bad = good;
    strcpy(bad.name, "other");
    bad.activation = 1.5f; /* clamping would hide this */
    msg = notify(&bad, sizeof(bad));
    assert(neural_handle_message(&msg) == -1);
    bad = good;
    strcpy(bad.name, "other");
    bad.bias = INFINITY;
    msg = notify(&bad, sizeof(bad));
    assert(neural_handle_message(&msg) == -1);
    bad = good;
    strcpy(bad.name, "other");
    bad.active = 2;
    msg = notify(&bad, sizeof(bad));
    assert(neural_handle_message(&msg) == -1);
    bad = good;
    memset(bad.name, 0, sizeof(bad.name));
    msg = notify(&bad, sizeof(bad));
    assert(neural_handle_message(&msg) == -1);
    assert(ns->node_count == 1 && ns->last_total_activation == 0.25f);
    reject_all_types(neural_handle_message, &good, sizeof(good));

    assert(neural_add_node(ns, "hidden", 0.1f) == 1);
    assert(ns->nodes[1].activation == 0.0f);
    assert(ns->nodes[1].active == 1);
    assert(neural_add_node(ns, "hidden", 0.0f) == -1);
    assert(neural_add_node(ns, "", 0.0f) == -1);
    assert(neural_add_node(ns, "x", NAN) == -1);
    char long_name[64];
    memset(long_name, 'n', sizeof(long_name) - 1);
    long_name[sizeof(long_name) - 1] = '\0';
    assert(neural_add_node(ns, long_name, 0.0f) == -1);

    assert(neural_connect(ns, 0, 1, 0.5f) == 0);
    assert(neural_connect(ns, 0, 1, 0.5f) == -1); /* duplicate */
    assert(neural_connect(ns, 0, 7, 0.5f) == -1);
    assert(neural_connect(ns, -1, 1, 0.5f) == -1);
    assert(neural_connect(ns, 1, 0, NAN) == -1);
    assert(ns->connection_count == 1);

    assert(neural_set_activation(ns, 1, 0.5f) == 0);
    assert(ns->last_total_activation == 0.75f);
    assert(neural_total_activation(ns) == 0.75f);
    assert(neural_set_activation(ns, 1, 1.5f) == -1);
    assert(ns->nodes[1].activation == 0.5f);
    assert(neural_set_activation(ns, 9, 0.5f) == -1);

    for (int i = 0; i < 200; i++) neural_run(ns);
    assert(ns->nodes[0].activation == 0.25f);
    assert(ns->nodes[1].activation == 0.5f);
    assert(ns->last_total_activation == 0.75f);
    neural_cleanup(ns);
    assert(ns->node_count == 0 && ns->connection_count == 0);
    neural_init(NULL);
    neural_run(NULL);
}

static void test_world_model(void) {
    assert(sizeof(WorldModelReportMsg) <= MAX_MESSAGE_SIZE);
    WorldModelState* wm = world_model_module_state();
    world_model_init(wm);
    assert(wm->entity_count == 0 && wm->relation_count == 0);
    assert(world_model_find_entity(wm, "none") == NULL);
    assert(world_model_find_entity(NULL, "none") == NULL);

    WorldModelReportMsg good;
    memset(&good, 0, sizeof(good));
    strcpy(good.name, "table");
    strcpy(good.type, "furniture");
    good.confidence = 0.9f;
    good.last_seen = 1700000000;
    Message msg = notify(&good, sizeof(good));
    assert(world_model_handle_message(&msg) == 0);
    assert(wm->entity_count == 1);
    const WorldEntity* e = world_model_find_entity(wm, "table");
    assert(e != NULL && strcmp(e->type, "furniture") == 0);
    assert(e->confidence == 0.9f && e->last_seen == 1700000000);
    assert(wm->relation_count == 0);
    /* Duplicate rejects instead of silently replacing. */
    assert(world_model_handle_message(&msg) == -1);
    assert(wm->entity_count == 1);

    WorldModelReportMsg bad = good;
    strcpy(bad.name, "chair");
    bad.confidence = -0.5f;
    msg = notify(&bad, sizeof(bad));
    assert(world_model_handle_message(&msg) == -1);
    bad = good;
    strcpy(bad.name, "chair");
    memset(bad.type, 0, sizeof(bad.type));
    msg = notify(&bad, sizeof(bad));
    assert(world_model_handle_message(&msg) == -1);
    bad = good;
    strcpy(bad.name, "chair");
    bad.last_seen = -1;
    msg = notify(&bad, sizeof(bad));
    assert(world_model_handle_message(&msg) == -1);
    assert(wm->entity_count == 1);
    reject_all_types(world_model_handle_message, &good, sizeof(good));

    assert(world_model_observe_entity(wm, "chair", "furniture",
                                      0.8f) == 1);
    assert(world_model_observe_entity(wm, "chair", "seat",
                                      0.7f) == -1);
    assert(strcmp(world_model_find_entity(wm, "chair")->type,
                  "furniture") == 0);
    assert(world_model_observe_entity(wm, "", "x", 0.5f) == -1);
    assert(world_model_observe_entity(wm, "x", "y", NAN) == -1);
    char long_name[64];
    memset(long_name, 'e', sizeof(long_name) - 1);
    long_name[sizeof(long_name) - 1] = '\0';
    assert(world_model_observe_entity(wm, long_name, "x", 0.5f) == -1);

    assert(world_model_add_relation(wm, "chair", "near", "table",
                                    0.6f) == 0);
    assert(world_model_add_relation(wm, "chair", "near", "table",
                                    0.6f) == -1);
    assert(world_model_add_relation(wm, "", "near", "table",
                                    0.6f) == -1);
    assert(world_model_add_relation(wm, "chair", "near", "table",
                                    2.0f) == -1);
    assert(wm->relation_count == 1);

    /* A causal relation yields an explicit, scoreable prediction.
     * Non-causal relations remain descriptive and are not predicted. */
    assert(world_model_add_relation(wm, "chair", "causes", "wet",
                                    0.75f) == 1);
    assert(world_model_add_relation(wm, "chair", "near", "window",
                                    0.95f) == 1);
    assert(world_model_predict(wm, "missing") == -1);
    assert(world_model_predict(wm, "chair") == 1);
    assert(wm->prediction_count == 1);
    assert(strcmp(wm->predictions[0].focus, "chair") == 0);
    assert(strcmp(wm->predictions[0].predicted, "wet") == 0);
    assert(wm->predictions[0].confidence == 0.75f);
    assert(wm->predictions[0].scored == 0);
    assert(wm->entity_count == 2); /* prediction is not an observation */
    assert(world_model_brier_score(wm) == -1.0f);
    assert(world_model_score_prediction(wm, 0, 1) == 0);
    assert(wm->predictions[0].occurred == 1);
    assert(wm->scored_prediction_count == 1);
    assert(fabsf(world_model_brier_score(wm) - 0.0625f) < 0.00001f);
    assert(world_model_score_prediction(wm, 0, 1) == -1);
    assert(world_model_score_prediction(wm, 0, 2) == -1);
    assert(world_model_score_prediction(wm, 1, 1) == -1);
    assert(world_model_predict(wm, "chair") == 1);
    assert(wm->prediction_count == 2);
    assert(world_model_score_prediction(wm, 1, 0) == 0);
    assert(fabsf(world_model_brier_score(wm) - 0.34375f) < 0.00001f);
    assert(world_model_predict(NULL, "chair") == -1);
    assert(world_model_predict(wm, "") == -1);
    assert(world_model_score_prediction(NULL, 0, 1) == -1);
    assert(world_model_brier_score(NULL) == -1.0f);

    for (int i = 0; i < 200; i++) world_model_run(wm);
    assert(wm->entity_count == 2 && wm->relation_count == 1);
    world_model_cleanup(wm);
    assert(wm->entity_count == 0 && wm->relation_count == 0);
    world_model_init(NULL);
    world_model_run(NULL);
}

static void test_evaluator(void) {
    assert(sizeof(EvaluatorReportMsg) <= MAX_MESSAGE_SIZE);
    EvaluatorState* ev = evaluator_module_state();
    evaluator_init(ev);
    assert(ev->metric_count == 0 && ev->evaluation_count == 0);
    assert(ev->last_score == -1.0f);
    assert(evaluator_score(ev) == -1.0f);
    assert(ev->evaluation_count == 0);
    assert(isnan(evaluator_get_metric(ev, "none")));
    assert(isnan(evaluator_get_metric(NULL, "none")));

    EvaluatorReportMsg good;
    memset(&good, 0, sizeof(good));
    strcpy(good.name, "accuracy");
    good.value = 0.8f;
    good.weight = 2.0f;
    Message msg = notify(&good, sizeof(good));
    assert(evaluator_handle_message(&msg) == 0);
    assert(ev->metric_count == 1);
    assert(evaluator_get_metric(ev, "accuracy") == 0.8f);
    assert(ev->last_score == -1.0f && ev->evaluation_count == 0);
    assert(evaluator_handle_message(&msg) == -1); /* duplicate */

    EvaluatorReportMsg bad = good;
    strcpy(bad.name, "speed");
    bad.weight = -1.0f;
    msg = notify(&bad, sizeof(bad));
    assert(evaluator_handle_message(&msg) == -1);
    bad = good;
    strcpy(bad.name, "speed");
    bad.value = INFINITY;
    msg = notify(&bad, sizeof(bad));
    assert(evaluator_handle_message(&msg) == -1);
    assert(ev->metric_count == 1);
    reject_all_types(evaluator_handle_message, &good, sizeof(good));

    assert(evaluator_set_metric(ev, "speed", 0.4f, 1.0f) == 1);
    assert(evaluator_set_metric(ev, "speed", 0.9f, 1.0f) == -1);
    assert(evaluator_get_metric(ev, "speed") == 0.4f);
    assert(evaluator_set_metric(ev, "", 0.5f, 1.0f) == -1);
    assert(evaluator_set_metric(ev, "x", 0.5f, -1.0f) == -1);

    float score = evaluator_score(ev);
    assert(score == (0.8f * 2.0f + 0.4f) / 3.0f);
    assert(ev->last_score == score && ev->evaluation_count == 1);
    for (int i = 0; i < 200; i++) evaluator_run(ev);
    assert(ev->evaluation_count == 1 && ev->last_score == score);

    evaluator_cleanup(ev);
    assert(ev->metric_count == 0 && ev->last_score == -1.0f);
    assert(evaluator_set_metric(ev, "weightless", 1.0f, 0.0f) == 0);
    assert(evaluator_score(ev) == -1.0f);
    assert(ev->evaluation_count == 0);
    evaluator_init(NULL);
    evaluator_run(NULL);
}

static void test_propagation(void) {
    assert(sizeof(PropagationReportMsg) <= MAX_MESSAGE_SIZE);
    PropagationState* p = propagation_module_state();
    propagation_init(p);
    assert(p->signal_strength == 0.0f && p->decay_rate == 0.0f);
    assert(p->propagation_enabled == 0);
    for (int i = 0; i < MAX_PROPAGATION_LAYERS; i++) {
        assert(p->layer_values[i] == 0.0f);
    }

    PropagationReportMsg good;
    memset(&good, 0, sizeof(good));
    good.layer_values[0] = 0.8f;
    good.layer_values[1] = 0.6f;
    good.layer_values[2] = 0.4f;
    good.layer_values[3] = 0.2f;
    good.signal_strength = 0.5f;
    good.decay_rate = 0.9f;
    good.propagation_enabled = 1;
    Message msg = notify(&good, sizeof(good));
    assert(propagation_handle_message(&msg) == 0);
    assert(p->layer_values[0] == 0.8f && p->layer_values[3] == 0.2f);
    assert(p->signal_strength == 0.5f && p->decay_rate == 0.9f);
    assert(p->propagation_enabled == 1);

    PropagationReportMsg bad = good;
    bad.layer_values[2] = 1.5f;
    msg = notify(&bad, sizeof(bad));
    assert(propagation_handle_message(&msg) == -1);
    bad = good;
    bad.decay_rate = NAN;
    msg = notify(&bad, sizeof(bad));
    assert(propagation_handle_message(&msg) == -1);
    bad = good;
    bad.propagation_enabled = 2;
    msg = notify(&bad, sizeof(bad));
    assert(propagation_handle_message(&msg) == -1);
    assert(p->layer_values[2] == 0.4f && p->decay_rate == 0.9f);
    reject_all_types(propagation_handle_message, &good, sizeof(good));

    propagation_signal(p, 0.3f);
    assert(p->signal_strength == 0.3f && p->layer_values[0] == 0.3f);
    propagation_signal(p, 1.5f);
    assert(p->signal_strength == 0.3f);
    propagation_signal(NULL, 0.5f);
    propagation_enable(p, 0);
    assert(p->propagation_enabled == 0);
    propagation_enable(p, 7);
    assert(p->propagation_enabled == 0);
    propagation_enable(p, 1);
    assert(p->propagation_enabled == 1);

    for (int i = 0; i < 200; i++) propagation_run(p);
    assert(p->layer_values[0] == 0.3f && p->layer_values[1] == 0.6f);
    assert(p->signal_strength == 0.3f && p->decay_rate == 0.9f);
    propagation_cleanup(p);
    assert(p->signal_strength == 0.0f && p->propagation_enabled == 0);
    propagation_init(NULL);
    propagation_run(NULL);
}

int main(void) {
    test_self();
    test_logic();
    test_neural();
    test_world_model();
    test_evaluator();
    test_propagation();
    printf("test_model_handlers: ok\n");
    return 0;
}
