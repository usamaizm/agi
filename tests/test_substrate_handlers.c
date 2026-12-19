/* Dummy-handler tranche 39: substrate-cluster handler
 * contracts. Accept records exactly; unknown types and
 * malformed payloads reject (-1) with state untouched;
 * nothing fabricates a default, transmission, channel,
 * drive, belief, or scenario, and nothing integrates,
 * fires, transmits, signals, decays, infers, or imagines
 * by message. */
#include "neuron.h"
#include "synapse.h"
#include "nervous_system.h"
#include "drive.h"
#include "theory_of_mind.h"
#include "counter_factual.h"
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

static void test_neuron(void) {
    assert(sizeof(NeuronReportMsg) <= MAX_MESSAGE_SIZE);
    NeuronState* s = neuron_module_state();
    neuron_init(s);
    neuron_init(NULL);
    assert(s->default_threshold == 1.0f);
    assert(s->default_decay_per_ms == 0.001f);
    assert(s->default_refractory_ms == 50);
    assert(s->run_count == 0);

    NeuronReportMsg good;
    memset(&good, 0, sizeof(good));
    good.default_threshold = 2.5f;
    good.default_decay_per_ms = 0.0f;
    good.default_refractory_ms = 0;
    good.run_count = 7;
    Message msg = notify(&good, sizeof(good));
    assert(neuron_handle_message(&msg) == 0);
    assert(s->default_threshold == 2.5f);
    assert(s->default_decay_per_ms == 0.0f);
    assert(s->default_refractory_ms == 0);
    assert(s->run_count == 7);

    NeuronReportMsg bad = good;
    bad.default_threshold = 0.0f;
    msg = notify(&bad, sizeof(bad));
    assert(neuron_handle_message(&msg) == -1);
    bad = good;
    bad.default_decay_per_ms = NAN;
    msg = notify(&bad, sizeof(bad));
    assert(neuron_handle_message(&msg) == -1);
    bad = good;
    bad.run_count = -1;
    msg = notify(&bad, sizeof(bad));
    assert(neuron_handle_message(&msg) == -1);
    assert(s->default_threshold == 2.5f && s->run_count == 7);
    reject_all_types(neuron_handle_message, &good, sizeof(good));

    /* Explicit API: invalid reset records nothing, non-finite
     * input integrates and counts nothing. */
    LifNeuron n;
    neuron_reset(&n, 1.0f, 0.01f, 50, 1000);
    neuron_reset(&n, -1.0f, 0.01f, 50, 2000);
    assert(n.threshold == 1.0f && n.last_update_ms == 1000);
    assert(neuron_integrate(&n, NAN, 1000) == false);
    assert(n.firings == 0 && n.absorbed == 0 && n.potential == 0.0f);
    assert(isnan(neuron_hill(NAN, 1.0f)));
    assert(isnan(neuron_hill(1.0f, INFINITY)));
    assert(neuron_integrate(&n, 2.0f, 1000) == true);
    assert(n.firings == 1);

    for (int i = 0; i < 200; i++) neuron_run(s);
    assert(s->run_count == 207);
    assert(s->default_threshold == 2.5f);
}

static void test_synapse(void) {
    assert(sizeof(SynapseReportMsg) <= MAX_MESSAGE_SIZE);
    SynapseState* s = synapse_module_state();
    synapse_init(s);
    synapse_init(NULL);
    assert(s->transmit_count == 0 && s->stdp_updates == 0);
    assert(s->run_count == 0);

    SynapseReportMsg good;
    memset(&good, 0, sizeof(good));
    good.transmit_count = 3;
    good.stdp_updates = 2;
    good.run_count = 5;
    Message msg = notify(&good, sizeof(good));
    assert(synapse_handle_message(&msg) == 0);
    assert(s->transmit_count == 3 && s->stdp_updates == 2);
    assert(s->run_count == 5);

    SynapseReportMsg bad = good;
    bad.stdp_updates = -1;
    msg = notify(&bad, sizeof(bad));
    assert(synapse_handle_message(&msg) == -1);
    assert(s->stdp_updates == 2);
    reject_all_types(synapse_handle_message, &good, sizeof(good));

    NervousChannel ch;
    memset(&ch, 0, sizeof(ch));
    strcpy(ch.source, "vision");
    strcpy(ch.target, "cognition");
    ch.weight = 0.5f;
    ch.enabled = 1;
    assert(isnan(synapse_transmit(&ch, NAN)));
    assert(ch.last_pre_ms == 0);
    assert(s->transmit_count == 3);
    assert(synapse_transmit(&ch, 2.0f) == 1.0f);
    assert(s->transmit_count == 4);
    synapse_set_weight(&ch, NAN);
    assert(ch.weight == 0.5f);
    synapse_set_stdp_enabled(&ch, 2);
    assert(ch.stdp_enabled == 0);
    synapse_set_stdp_enabled(&ch, 1);
    assert(ch.stdp_enabled == 1);
    /* Extreme timestamps: outside the window, no overflow. */
    synapse_stdp(&ch, INT64_MIN, INT64_MAX);
    assert(ch.weight == 0.5f);
    assert(s->stdp_updates == 2);
    assert(synapse_is_reflex(NULL) == -1);
    assert(synapse_is_reflex(&ch) == 0);

    for (int i = 0; i < 200; i++) synapse_run(s);
    assert(s->run_count == 205);
    assert(s->transmit_count == 4 && s->stdp_updates == 2);
}

static void test_nervous_system(void) {
    assert(sizeof(NervousSystemReportMsg) <= MAX_MESSAGE_SIZE);
    NervousSystemState* ns = nervous_system_module_state();
    nervous_system_init(ns);
    nervous_system_init(NULL);
    assert(ns->channel_count == 4);
    assert(ns->sensory_count == 2 && ns->motor_count == 1);
    assert(ns->last_signal_load == 0.0f);
    assert(nervous_system_signal_load(NULL) == -1.0f);

    NervousSystemReportMsg good;
    memset(&good, 0, sizeof(good));
    strcpy(good.source, "hearing");
    strcpy(good.target, "motor");
    good.type = NERVOUS_SIGNAL_MOTOR;
    good.intensity = 0.25f;
    good.enabled = 1;
    good.weight = -0.5f;
    good.reflex = 1;
    good.last_pre_ms = 10;
    good.last_post_ms = 12;
    good.stdp_enabled = 0;
    Message msg = notify(&good, sizeof(good));
    assert(nervous_system_handle_message(&msg) == 0);
    assert(ns->channel_count == 5);
    assert(ns->motor_count == 2 && ns->sensory_count == 2);
    assert(ns->last_signal_load == 0.25f);
    const NervousChannel* ch = &ns->channels[4];
    assert(strcmp(ch->source, "hearing") == 0);
    assert(ch->weight == -0.5f && ch->reflex == 1);
    assert(ch->last_pre_ms == 10 && ch->last_post_ms == 12);

    /* Duplicate pair, bad flag, clamped intensity, and
     * non-zero padding all reject with state untouched. */
    msg = notify(&good, sizeof(good));
    assert(nervous_system_handle_message(&msg) == -1);
    NervousSystemReportMsg bad = good;
    strcpy(bad.target, "speech");
    bad.enabled = 2;
    msg = notify(&bad, sizeof(bad));
    assert(nervous_system_handle_message(&msg) == -1);
    bad = good;
    strcpy(bad.target, "speech");
    bad.intensity = 1.5f;
    msg = notify(&bad, sizeof(bad));
    assert(nervous_system_handle_message(&msg) == -1);
    bad = good;
    strcpy(bad.target, "speech");
    bad.source[10] = 'x';
    msg = notify(&bad, sizeof(bad));
    assert(nervous_system_handle_message(&msg) == -1);
    assert(ns->channel_count == 5);
    reject_all_types(nervous_system_handle_message, &good, sizeof(good));

    /* Explicit API hardening. */
    assert(nervous_system_add_channel(ns, "vision", "cognition",
                                      NERVOUS_SIGNAL_SENSORY) == -1);
    assert(nervous_system_add_channel(
               ns, "a-name-that-is-far-too-long-for-the-field",
               "cognition", NERVOUS_SIGNAL_SENSORY) == -1);
    assert(nervous_system_add_channel(ns, "touch", "cognition",
                                      (NervousSignalType)99) == -1);
    assert(ns->channel_count == 5);
    assert(nervous_system_signal(ns, "vision", "cognition", 2.0f) == -1);
    assert(ns->channels[0].intensity == 0.0f);
    assert(nervous_system_signal(ns, "vision", "cognition", 0.5f) == 0);
    assert(ns->last_signal_load == 0.75f);
    assert(nervous_system_signal(ns, "nope", "cognition", 0.5f) == -1);

    for (int i = 0; i < 200; i++) nervous_system_run(ns);
    assert(ns->channel_count == 5);
    assert(ns->last_signal_load == 0.75f);
}

static void test_drive(void) {
    assert(sizeof(DriveReportMsg) <= MAX_MESSAGE_SIZE);
    DriveState* d = drive_module_state();
    drive_init(d);
    drive_init(NULL);
    assert(d->drive_count == 0 && d->total_urgency == 0.0f);
    assert(drive_get_strongest(d) == (AppType)-1);
    assert(drive_get_urgency(NULL) == -1.0f);

    DriveReportMsg good;
    memset(&good, 0, sizeof(good));
    good.type = APPETITE_CURIOSITY;
    strcpy(good.name, "Curiosity");
    good.current = 0.1f;
    good.target = 0.5f;
    good.threshold = 0.3f;
    good.decay = 0.99f;
    good.active = 1;
    Message msg = notify(&good, sizeof(good));
    assert(drive_handle_message(&msg) == 0);
    assert(d->drive_count == 1);
    assert(fabsf(d->total_urgency - 0.2f) < 0.0001f);
    assert(drive_get_strongest(d) == APPETITE_CURIOSITY);

    DriveReportMsg bad = good;
    bad.type = MAX_DRIVES;
    msg = notify(&bad, sizeof(bad));
    assert(drive_handle_message(&msg) == -1);
    bad = good;
    bad.current = -1.0f;   /* active but unreported */
    msg = notify(&bad, sizeof(bad));
    assert(drive_handle_message(&msg) == -1);
    bad = good;
    bad.active = 2;
    msg = notify(&bad, sizeof(bad));
    assert(drive_handle_message(&msg) == -1);
    assert(d->drive_count == 1);
    assert(d->drives[APPETITE_CURIOSITY].current == 0.1f);
    reject_all_types(drive_handle_message, &good, sizeof(good));

    /* Inactive slot with unreported values records exactly. */
    DriveReportMsg idle;
    memset(&idle, 0, sizeof(idle));
    idle.type = APPETITE_SLEEP;
    strcpy(idle.name, "Sleep");
    idle.current = -1.0f;
    idle.target = -1.0f;
    idle.threshold = -1.0f;
    idle.decay = -1.0f;
    idle.active = 0;
    msg = notify(&idle, sizeof(idle));
    assert(drive_handle_message(&msg) == 0);
    assert(d->drive_count == 1);

    drive_update(d, APPETITE_CURIOSITY, 0.25f);
    assert(fabsf(d->total_urgency - 0.05f) < 0.0001f);
    drive_update(d, APPETITE_CURIOSITY, NAN);
    assert(d->drives[APPETITE_CURIOSITY].current == 0.25f);

    for (int i = 0; i < 200; i++) drive_run(d);
    assert(d->drives[APPETITE_CURIOSITY].current == 0.25f);
    assert(fabsf(d->total_urgency - 0.05f) < 0.0001f);
}

static void test_theory_of_mind(void) {
    assert(sizeof(TheoryOfMindReportMsg) <= MAX_MESSAGE_SIZE);
    ToMState* ts = theory_of_mind_module_state();
    theory_of_mind_init(ts);
    theory_of_mind_init(NULL);
    assert(ts->agent_count == 1);
    assert(ts->agents[0].rapport == -1.0f);
    assert(tom_get_awareness(ts) == -1.0f);
    assert(tom_count_agents(NULL) == -1);
    assert(tom_count_beliefs(NULL) == -1);

    TheoryOfMindReportMsg good;
    memset(&good, 0, sizeof(good));
    strcpy(good.agent_name, "usama");
    strcpy(good.proposition, "the build is green");
    good.value = TOM_BELIEF_TRUE;
    good.confidence = 0.9f;
    good.acquired = 100;
    good.rapport = 0.8f;
    good.interactions = 4;
    good.last_seen = 120;
    good.social_awareness = 0.6f;
    good.total_inferences = 2;
    good.cycles = 9;
    Message msg = notify(&good, sizeof(good));
    assert(theory_of_mind_handle_message(&msg) == 0);
    assert(ts->agent_count == 2);
    assert(tom_count_beliefs(ts) == 1);
    assert(ts->agents[1].rapport == 0.8f);
    assert(ts->agents[1].interactions == 4);
    assert(ts->agents[1].beliefs[0].confidence == 0.9f);
    assert(tom_get_awareness(ts) == 0.6f);
    assert(ts->total_inferences == 2 && ts->cycles == 9);

    /* Repeated proposition, bad confidence, totals-only with
     * belief fields set: all reject untouched. */
    msg = notify(&good, sizeof(good));
    assert(theory_of_mind_handle_message(&msg) == -1);
    TheoryOfMindReportMsg bad = good;
    strcpy(bad.proposition, "another");
    bad.confidence = 1.5f;
    msg = notify(&bad, sizeof(bad));
    assert(theory_of_mind_handle_message(&msg) == -1);
    memset(&bad, 0, sizeof(bad));
    bad.rapport = -1.0f;
    bad.social_awareness = -1.0f;
    bad.confidence = 0.5f;
    msg = notify(&bad, sizeof(bad));
    assert(theory_of_mind_handle_message(&msg) == -1);
    assert(ts->agent_count == 2 && tom_count_beliefs(ts) == 1);
    reject_all_types(theory_of_mind_handle_message, &good, sizeof(good));

    /* Totals-only report records exactly. */
    TheoryOfMindReportMsg totals;
    memset(&totals, 0, sizeof(totals));
    totals.rapport = -1.0f;
    totals.social_awareness = -1.0f;
    totals.total_inferences = 3;
    totals.cycles = 10;
    msg = notify(&totals, sizeof(totals));
    assert(theory_of_mind_handle_message(&msg) == 0);
    assert(tom_get_awareness(ts) == -1.0f);
    assert(ts->total_inferences == 3 && ts->cycles == 10);
    assert(ts->agent_count == 2);

    /* Explicit API hardening. */
    assert(tom_register_agent(ts, "usama") == 1);
    assert(tom_register_agent(
               ts, "a-name-far-too-long-for-the-field") == -1);
    int idx = tom_register_agent(ts, "chatgpt");
    assert(idx == 2);
    assert(ts->agents[idx].rapport == -1.0f);
    assert(tom_add_belief(ts, idx, "p", TOM_BELIEF_TRUE, 0.5f) == 0);
    assert(tom_add_belief(ts, idx, "p", TOM_BELIEF_FALSE, 0.25f) == 0);
    assert(ts->agents[idx].beliefs[0].value == TOM_BELIEF_FALSE);
    assert(ts->agents[idx].beliefs[0].confidence == 0.25f);
    assert(tom_add_belief(ts, idx, "q", TOM_BELIEF_TRUE, NAN) == -1);
    assert(tom_add_goal(ts, idx, "finish") == 0);
    assert(tom_add_goal(ts, idx, "finish") == -1);
    assert(tom_infer_second_order(ts, 1, idx, "p") == -1);
    assert(ts->total_inferences == 3);

    for (int i = 0; i < 200; i++) theory_of_mind_run(ts);
    assert(ts->agent_count == 3);
    assert(ts->total_inferences == 3);
}

static void test_counter_factual(void) {
    assert(sizeof(CounterFactualReportMsg) <= MAX_MESSAGE_SIZE);
    CounterFactualState* cs = counter_factual_module_state();
    counter_factual_init(cs);
    counter_factual_init(NULL);
    assert(cs->scenario_count == 0);
    assert(counter_factual_count(NULL) == -1);
    assert(counter_factual_get_utility(cs) == -1.0f);

    CounterFactualReportMsg good;
    memset(&good, 0, sizeof(good));
    strcpy(good.antecedent, "What if rain?");
    strcpy(good.actual, "rain leads to wet");
    strcpy(good.imagined, "If no rain then no wet");
    good.confidence = 0.7f;
    good.utility = -1.0f;
    good.generated = 50;
    good.times_used = 1;
    good.total_generated = 1;
    good.useful_count = 0;
    good.imagination_depth = 0.4f;
    good.learning_rate = 0.1f;
    good.last_generated = 50;
    Message msg = notify(&good, sizeof(good));
    assert(counter_factual_handle_message(&msg) == 0);
    assert(cs->scenario_count == 1);
    assert(cs->scenarios[0].confidence == 0.7f);
    assert(cs->scenarios[0].utility == -1.0f);
    assert(cs->total_generated == 1 && cs->last_generated == 50);

    msg = notify(&good, sizeof(good));
    assert(counter_factual_handle_message(&msg) == -1);
    CounterFactualReportMsg bad = good;
    strcpy(bad.antecedent, "What if sun?");
    bad.confidence = 2.0f;
    msg = notify(&bad, sizeof(bad));
    assert(counter_factual_handle_message(&msg) == -1);
    bad = good;
    strcpy(bad.antecedent, "bad|pipe");
    msg = notify(&bad, sizeof(bad));
    assert(counter_factual_handle_message(&msg) == -1);
    assert(cs->scenario_count == 1);
    reject_all_types(counter_factual_handle_message, &good, sizeof(good));

    /* Explicit API: no rand() confidence, duplicate returns
     * existing unchanged, marking counts exactly. */
    int idx = counter_factual_generate(cs, "A?", "A", "not A");
    assert(idx == 1);
    assert(cs->scenarios[idx].confidence == -1.0f);
    assert(cs->scenarios[idx].utility == -1.0f);
    assert(counter_factual_generate(cs, "A?", "A", "not A") == idx);
    assert(cs->scenario_count == 2);
    assert(counter_factual_generate(cs, "bad|pipe", "x", "y") == -1);
    counter_factual_mark_useful(cs, idx);
    assert(cs->scenarios[idx].times_used == 1);
    assert(cs->scenarios[idx].utility == -1.0f);
    assert(cs->useful_count == 1);
    assert(counter_factual_get_utility(cs) == 0.5f);
    assert(counter_factual_get_best(cs) != NULL);

    counter_factual_imagine_alternatives(cs, "the decision");
    assert(cs->scenario_count == 3);
    assert(strcmp(cs->scenarios[2].antecedent,
                  "What if the decision was different") == 0);

    float depth = cs->imagination_depth;
    for (int i = 0; i < 200; i++) counter_factual_run(cs);
    assert(cs->imagination_depth == depth);
    assert(cs->scenario_count == 3);
}

int main(void) {
    test_neuron();
    test_synapse();
    test_nervous_system();
    test_drive();
    test_theory_of_mind();
    test_counter_factual();
    printf("test_substrate_handlers: OK\n");
    return 0;
}
