#include "kernel.h"
#include "reactor.h"
#include "router.h"
#include "sensors.h"
#include "harness.h"
#include "cognition.h"
#include "knowledge_graph.h"
#include "tests/kg_seed_accepted.h"
#include "observation.h"
#include "attention.h"
#include "working_memory.h"
#include "event_bus.h"
#include "episodic_memory.h"
#include "memory.h"
#include "counter_factual.h"
#include "curiosity.h"
#include "learning.h"
#include "metacognition.h"
#include "calibration.h"
#include "timer.h"
#include "clock.h"
#include "port.h"

#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>
#include <stdint.h>

/* Milestone B (design §5, §12): typed sensor observations reach
 * cognition through the production message path and leave measurable
 * state changes. Message receipt alone is never the evidence: every
 * assertion below is on cognition state (perceptions, cycles,
 * concept activation, episodic records) or on the supervisor's
 * per-message accounting.
 *
 * The dedup table (cognition.c, file-static) and the sensors'
 * per-source seq counters persist for the life of the process by
 * design, so each phase uses its own source names and tracks its own
 * seq. Phases re-init the kernel and the module states; they never
 * assume a fresh process. */

static int reject_handler(const Message* msg) {
    (void)msg;
    return -1;
}

static Concept* find_concept(Cognition* c, const char* name) {
    for (int i = 0; i < c->concept_count; i++) {
        if (strcmp(c->concepts[i].name, name) == 0) return &c->concepts[i];
    }
    return NULL;
}

static float relation_strength(Cognition* c, const char* from,
                               const char* to) {
    for (int i = 0; i < c->relation_count; i++) {
        if (strcmp(c->relations[i].from, from) == 0 &&
            strcmp(c->relations[i].to, to) == 0) {
            return c->relations[i].strength;
        }
    }
    return -1.0f;
}

static int float_eq(float a, float b) {
    return fabsf(a - b) < 1e-6f;
}

static Observation make_obs(const char* source, int sensor_id, uint32_t seq,
                            int64_t ms, float value, float precision) {
    Observation obs;
    memset(&obs, 0, sizeof(obs));
    obs.magic = OBSERVATION_MAGIC;
    obs.seq = seq;
    obs.measured_ms = ms;
    if (source) {
        size_t n = strlen(source);
        if (n >= sizeof(obs.source)) n = sizeof(obs.source) - 1;
        memcpy(obs.source, source, n);
    }
    obs.sensor_id = sensor_id;
    obs.modality = OBS_SENSOR;
    obs.value = value;
    obs.precision = precision;
    return obs;
}

static int send_obs(const Observation* obs) {
    int sensors_port = kernel_get_port("sensors");
    if (sensors_port < 0) return -1;
    return kernel_send(sensors_port, "cognition", obs, sizeof(*obs),
                       MSG_OBSERVATION);
}

static void init_cognition_side(void) {
    cognition_init(cognition_module_state());
    attention_init(attention_module_state());
    working_memory_init(working_memory_module_state());
    episodic_memory_init(episodic_memory_module_state());
    event_bus_init(event_bus_module_state());
    memory_init(memory_module_state());
    counter_factual_init(counter_factual_module_state());
    curiosity_init(curiosity_get());
}

/* Register the five Milestone A/B modules and wire them with the
 * production harness. When with_cognition is 0 the cognition module
 * is left unregistered, so the harness must still connect (the
 * decoupling rule) with typed delivery off. */
static void register_and_connect(int with_cognition) {
    assert(kernel_init() == 0);
    reactor_init(reactor_module_state());
    timer_init(timer_module_state());

    KernelModule sensors_mod = {0};
    sensors_mod.run_autonomous = sensors_run;
    assert(kernel_register_module("sensors", &sensors_mod) >= 0);
    kernel_set_module_state("sensors", sensors_module_state());

    KernelModule wm_mod = {0};
    wm_mod.run_autonomous = working_memory_run;
    wm_mod.handle_message = working_memory_handle_message;
    assert(kernel_register_module("working_memory", &wm_mod) >= 0);
    kernel_set_module_state("working_memory", working_memory_module_state());

    KernelModule bus_mod = {0};
    bus_mod.handle_message = event_bus_handle_message;
    assert(kernel_register_module("event_bus", &bus_mod) >= 0);
    kernel_set_module_state("event_bus", event_bus_module_state());

    KernelModule episodic_mod = {0};
    episodic_mod.handle_message = episodic_memory_handle_message;
    assert(kernel_register_module("episodic_memory", &episodic_mod) >= 0);
    kernel_set_module_state("episodic_memory", episodic_memory_module_state());

    if (with_cognition) {
        KernelModule cog_mod = {0};
        cog_mod.run_autonomous = cognition_run;
        assert(kernel_register_module("cognition", &cog_mod) >= 0);
        kernel_set_module_state("cognition", cognition_module_state());
    }

    sensors_init(sensors_module_state());
    working_memory_init(working_memory_module_state());
    event_bus_init(event_bus_module_state());
    episodic_memory_init(episodic_memory_module_state());
    router_init(router_module_state());
    init_cognition_side();

    harness_init();
    assert(harness_connect() == 0);
}

static int has_episode(EpisodicMemoryState* em, const char* source,
                       const char* event) {
    for (int i = 0; i < em->episode_count; i++) {
        if (strcmp(em->episodes[i].source, source) == 0 &&
            strcmp(em->episodes[i].event, event) == 0) {
            return 1;
        }
    }
    return 0;
}

static float stub_reading = 0.0f;

static float stub_read(void* ctx) {
    (void)ctx;
    return stub_reading;
}

static int64_t sensor_last_updated(const char* name) {
    SensorsState* s = sensors_module_state();
    for (int i = 0; i < s->count; i++) {
        if (strcmp(s->sensors[i].name, name) == 0) return s->sensors[i].last_updated;
    }
    return -1;
}

static void fire_sensor_timer(void) {
    uint32_t magic = SENSORS_TIMER_MAGIC;
    assert(kernel_send(-1, "sensors", &magic, sizeof(magic), MSG_TIMER) == 0);
    assert(kernel_poll_once(0) == 0);
}

int main(void) {
    counter_factual_init(NULL);
    Cognition* c = cognition_module_state();

    /* Corrupted negative/oversized counters must fail closed before
     * perception can index the concept or relation arrays. */
    cognition_init(c);
    c->concept_count = -1;
    c->relation_count = -1;
    cognition_perceive(c, "alpha causes beta");
    assert(c->concept_count == -1 && c->relation_count == -1);
    cognition_init(c);
    c->concept_count = MAX_CONCEPTS + 1;
    c->relation_count = MAX_RELATIONS + 1;
    cognition_perceive(c, "gamma causes delta");
    assert(c->concept_count == MAX_CONCEPTS + 1);
    assert(c->relation_count == MAX_RELATIONS + 1);
    assert(c->perceptions == 0);
    cognition_init(c);

    /* ---- Phase 1: handler validation matrix, mapping, dedup (direct) ---- */
    assert(kernel_init() == 0);
    init_cognition_side();
    /* No kernel registration here: the handler is exercised directly,
     * so a failure cannot be confused with a wiring problem. */

    Observation base = make_obs("m_probe", 7, 1, 1000, 3.0f, 1.0f);
    int sensor_port = port_create(get_port_manager(), "sensors");
    assert(sensor_port >= 0);
    Message msg;
    memset(&msg, 0, sizeof(msg));
    msg.from_port = sensor_port;
    msg.type = MSG_OBSERVATION;
    msg.size = sizeof(Observation);
    memcpy(msg.data, &base, sizeof(base));

    /* A well-formed payload from any non-sensor port is not sensor evidence. */
    Message forged = msg;
    forged.from_port = -1;
    assert(cognition_handle_message(&forged) == -1);
    assert(c->perceptions == 0);

    assert(cognition_handle_message(NULL) == -1);
    assert(c->perceptions == 0);

    Message wrong_type = msg;
    wrong_type.type = MSG_NOTIFY;
    assert(cognition_handle_message(&wrong_type) == -1);

    Message short_msg = msg;
    short_msg.size = sizeof(Observation) - 1;
    assert(cognition_handle_message(&short_msg) == -1);

    Message long_msg = msg;
    long_msg.size = sizeof(Observation) + 1;
    assert(cognition_handle_message(&long_msg) == -1);

    Observation bad = base;
    bad.magic = 0;
    memcpy(msg.data, &bad, sizeof(bad));
    assert(cognition_handle_message(&msg) == -1);

    bad = base;
    bad.modality = (ObservationModality)2;
    memcpy(msg.data, &bad, sizeof(bad));
    assert(cognition_handle_message(&msg) == -1);

    bad = base;
    bad.source[0] = '\0';
    memcpy(msg.data, &bad, sizeof(bad));
    assert(cognition_handle_message(&msg) == -1);

    bad = base;
    memset(bad.source, 'x', sizeof(bad.source)); /* no NUL in 32 bytes */
    memcpy(msg.data, &bad, sizeof(bad));
    assert(cognition_handle_message(&msg) == -1);

    bad = base;
    bad.sensor_id = -1;
    memcpy(msg.data, &bad, sizeof(bad));
    assert(cognition_handle_message(&msg) == -1);

    bad = base;
    bad.value = NAN;
    memcpy(msg.data, &bad, sizeof(bad));
    assert(cognition_handle_message(&msg) == -1);

    bad = base;
    bad.value = INFINITY;
    memcpy(msg.data, &bad, sizeof(bad));
    assert(cognition_handle_message(&msg) == -1);

    bad = base;
    bad.precision = NAN;
    memcpy(msg.data, &bad, sizeof(bad));
    assert(cognition_handle_message(&msg) == -1);

    bad = base;
    bad.precision = -0.5f;
    memcpy(msg.data, &bad, sizeof(bad));
    assert(cognition_handle_message(&msg) == -1);

    bad = base;
    bad.measured_ms = 0;
    memcpy(msg.data, &bad, sizeof(bad));
    assert(cognition_handle_message(&msg) == -1);

    bad = base;
    bad.seq = 0;
    memcpy(msg.data, &bad, sizeof(bad));
    assert(cognition_handle_message(&msg) == -1);

    /* Every rejection above left no state behind. */
    assert(c->perceptions == 0);
    assert(find_concept(c, "m_probe") == NULL);

    /* Valid: concept, squash, timestamp, perception, audit trail. */
    memcpy(msg.data, &base, sizeof(base));
    assert(cognition_handle_message(&msg) == 0);
    Concept* concept = find_concept(c, "m_probe");
    assert(concept != NULL);
    assert(concept->type == PERCEPT_EVENT);
    assert(float_eq(concept->activation, 3.0f / 4.0f));
    assert(concept->last_observed == 1000);
    assert(c->perceptions == 1);
    assert(c->observation_pending);
    assert(strcmp(c->last_observation, "sensor:m_probe=3@1000") == 0);
    const EventBusEvent* latest = event_bus_latest(event_bus_module_state());
    assert(latest != NULL);
    assert(latest->type == EVENT_BUS_PERCEPT_RECEIVED);
    assert(strcmp(latest->source, "cognition") == 0);
    assert(strcmp(latest->payload, "sensor:m_probe=3@1000") == 0);

    /* Duplicate seq: rejected, nothing changes. */
    assert(cognition_handle_message(&msg) == -1);
    assert(c->perceptions == 1);
    assert(float_eq(find_concept(c, "m_probe")->activation, 3.0f / 4.0f));

    /* Seq gap: accepted, gap counted, latest wins. */
    Observation gap = make_obs("m_probe", 7, 3, 2000, 1.0f, 1.0f);
    memcpy(msg.data, &gap, sizeof(gap));
    assert(cognition_handle_message(&msg) == 0);
    assert(cognition_observation_dropped("m_probe") == 1);
    assert(c->perceptions == 2);
    assert(float_eq(find_concept(c, "m_probe")->activation, 1.0f / 2.0f));
    assert(find_concept(c, "m_probe")->last_observed == 2000);

    /* Stale time: rejected even with a fresh seq. */
    Observation stale = make_obs("m_probe", 7, 4, 1500, 1.0f, 1.0f);
    memcpy(msg.data, &stale, sizeof(stale));
    assert(cognition_handle_message(&msg) == -1);
    assert(c->perceptions == 2);

    /* Same (source, seq) with a different value: a conflict, rejected. */
    Observation conflict = make_obs("m_probe", 7, 3, 2500, 9.0f, 1.0f);
    memcpy(msg.data, &conflict, sizeof(conflict));
    assert(cognition_handle_message(&msg) == -1);
    assert(c->perceptions == 2);

    /* Next valid seq continues after the gap accounting. */
    Observation next = make_obs("m_probe", 7, 4, 3000, 12.5f, 1.0f);
    memcpy(msg.data, &next, sizeof(next));
    assert(cognition_handle_message(&msg) == 0);
    assert(cognition_observation_dropped("m_probe") == 1);
    assert(c->perceptions == 3);
    assert(float_eq(find_concept(c, "m_probe")->activation, 12.5f / 13.5f));
    assert(find_concept(c, "m_probe")->last_observed == 3000);

    /* Dedup is per source: a second source starts its own sequence. */
    Observation other = make_obs("m_probe2", 8, 1, 500, 2.0f, 1.0f);
    memcpy(msg.data, &other, sizeof(other));
    assert(cognition_handle_message(&msg) == 0);
    assert(cognition_observation_dropped("m_probe2") == 0);
    assert(cognition_observation_dropped("no_such_source") == -1);

    /* A negative reading takes the 0.1f branch, not the squash. */
    Observation neg = make_obs("m_probe", 7, 5, 4000, -5.0f, 1.0f);
    memcpy(msg.data, &neg, sizeof(neg));
    assert(cognition_handle_message(&msg) == 0);
    assert(float_eq(find_concept(c, "m_probe")->activation, 0.1f));

    /* Spotlight edge (inherited text-path rule): a very small reading
     * has novelty ~0.98, so its salience clears the 0.5 spotlight
     * threshold and the concept gains the usual +0.15. Pinned here so
     * the behavior is explicit, not accidental. */
    Observation tiny = make_obs("m_probe", 7, 6, 5000, 0.02f, 1.0f);
    memcpy(msg.data, &tiny, sizeof(tiny));
    assert(cognition_handle_message(&msg) == 0);
    assert(float_eq(find_concept(c, "m_probe")->activation,
                    0.02f / 1.02f + 0.15f));

    /* Prediction interaction, matching antecedent: a text-taught
     * causal relation about the sensor applies to its readings. */
    cognition_init(c);
    attention_init(attention_module_state());
    cognition_perceive(c, "m_probe causes alert");
    assert(c->relation_count == 1);
    Observation pred = make_obs("m_probe", 7, 7, 6000, 3.0f, 1.0f);
    memcpy(msg.data, &pred, sizeof(pred));
    assert(cognition_handle_message(&msg) == 0);
    cognition_run(c);
    assert(c->prediction_pending);
    assert(strcmp(c->last_prediction, "If m_probe then alert") == 0);
    cognition_record_prediction_outcome(c, "If m_probe then alert", true);
    assert(c->predictions_scored == 1);
    assert(c->predictions_correct == 1);
    assert(float_eq(c->prediction_accuracy, 1.0f));
    assert(!c->prediction_pending);

    /* Prediction interaction, non-matching antecedent: no prediction. */
    cognition_init(c);
    attention_init(attention_module_state());
    cognition_perceive(c, "gyro causes drift");
    Observation nopred = make_obs("m_probe", 7, 8, 7000, 3.0f, 1.0f);
    memcpy(msg.data, &nopred, sizeof(nopred));
    assert(cognition_handle_message(&msg) == 0);
    cognition_run(c);
    assert(!c->prediction_pending);
    assert(c->last_prediction[0] == '\0');

    /* ---- D5: reactor outcome entry, score-before-act ----
     * A pending prediction is scored against the next typed
     * observation inside cognition_perceive_observation, before the
     * cycle's cognition_act can create the next prediction. Exact
     * source-name match against the pending consequent only; a
     * non-matching source leaves the prediction pending (a sensor
     * cannot express negation, so absence is never incorrect).
     * Fresh source names: the dedup table persists process-wide. */
    cognition_init(c);
    attention_init(attention_module_state());
    learning_init(learning_module_state());
    metacognition_init(metacognition_module_state());
    /* Deterministic: expiry is covered by test_learning_loop; here
     * the pending prediction must not age out mid-phase. */
    metacognition_module_state()->prediction_timeout_ms = 86400000;
    calibration_init(calibration_module_state());
    cognition_perceive(c, "d5rain causes d5wet");
    cognition_cycle(c);
    assert(c->prediction_pending);
    assert(strcmp(c->last_prediction, "If d5rain then d5wet") == 0);
    cognition_perceive(c, "d5wet causes d5flood");
    cognition_cycle(c);
    /* Still the rain->wet prediction: act cannot replace a pending
     * prediction, which is exactly why scoring must come first. */
    assert(c->prediction_pending);
    assert(strcmp(c->last_prediction, "If d5rain then d5wet") == 0);
    assert(float_eq(relation_strength(c, "d5rain", "d5wet"), 0.5f));
    assert(float_eq(relation_strength(c, "d5wet", "d5flood"), 0.5f));

    /* Non-matching observation: no outcome, prediction stays
     * pending, nothing is scored, strength does not move. Reuse the
     * already-seen m_probe source with a fresh seq: the dedup table has
     * eight process-wide slots and the built-in sensors still need
     * slots for phase 3, so this phase may introduce only one new
     * source (d5wet, the matching consequent below). */
    Observation d5_other = make_obs("m_probe", 7, 9, 8000, 3.0f, 1.0f);
    memcpy(msg.data, &d5_other, sizeof(d5_other));
    assert(cognition_handle_message(&msg) == 0);
    cognition_run(c);
    assert(c->prediction_pending);
    assert(strcmp(c->last_prediction, "If d5rain then d5wet") == 0);
    assert(c->predictions_scored == 0);
    assert(float_eq(relation_strength(c, "d5rain", "d5wet"), 0.5f));

    /* Matching observation (source == pending consequent): scored
     * inside perceive, before any cycle runs -- strength +0.05
     * exactly, pending slot freed. */
    Observation d5_wet = make_obs("d5wet", 10, 1, 9000, 3.0f, 1.0f);
    memcpy(msg.data, &d5_wet, sizeof(d5_wet));
    assert(cognition_handle_message(&msg) == 0);
    assert(!c->prediction_pending);
    assert(c->predictions_scored == 1 && c->predictions_correct == 1);
    assert(float_eq(relation_strength(c, "d5rain", "d5wet"), 0.55f));

    /* Score-before-act ordering: the same observation's cycle now
     * predicts the next link. Had scoring not freed the pending
     * slot first, cognition_act could not have created this. */
    cognition_run(c);
    assert(c->prediction_pending);
    assert(strcmp(c->last_prediction, "If d5wet then d5flood") == 0);

    /* Exactly once: a repeat d5wet reading neither re-scores
     * rain->wet nor matches the pending flood consequent. */
    Observation d5_wet2 = make_obs("d5wet", 10, 2, 10000, 3.0f, 1.0f);
    memcpy(msg.data, &d5_wet2, sizeof(d5_wet2));
    assert(cognition_handle_message(&msg) == 0);
    cognition_run(c);
    assert(c->predictions_scored == 1);
    assert(float_eq(relation_strength(c, "d5rain", "d5wet"), 0.55f));
    assert(c->prediction_pending);
    assert(strcmp(c->last_prediction, "If d5wet then d5flood") == 0);

    /* The -0.05 half of the shared credit assignment is reachable
     * only through the terminal router's negation match; reactor
     * mode never scores incorrect from a sensor. Same steps, so
     * wet->flood moves by exactly -0.05 here. */
    assert(cognition_process_outcome(c, "not d5flood") == 1);
    assert(float_eq(relation_strength(c, "d5wet", "d5flood"), 0.45f));
    assert(c->predictions_scored == 2 && c->predictions_correct == 1);
    assert(!c->prediction_pending);

    /* Leave the shared learning/metacognition stores clean for the
     * phases below, which do not init them. */
    learning_init(learning_module_state());
    metacognition_init(metacognition_module_state());
    calibration_init(calibration_module_state());

    kernel_shutdown();

    /* ---- Phase 2: mixed drain via the kernel (§7 property) ---- */
    register_and_connect(1);
    assert(harness_cognition_observations_ready() == 1);
    c = cognition_module_state();
    int perc_before = c->perceptions;
    int cycles_before = c->cycles;

    /* Reuse m_probe2 (seq 1 from phase 1) so the process-wide dedup
     * table keeps a free slot for g_probe in phase 4. */
    Observation malformed = make_obs("m_probe2", 8, 2, 1000, 2.0f, 1.0f);
    malformed.magic = 0;
    assert(send_obs(&malformed) == 0);
    Observation valid = make_obs("m_probe2", 8, 2, 1000, 2.0f, 1.0f);
    assert(send_obs(&valid) == 0);
    assert(kernel_poll_once(0) == 0);
    /* The malformed sibling did not suppress the valid activation. */
    assert(c->perceptions == perc_before + 1);
    assert(c->cycles == cycles_before + 1);
    concept = find_concept(c, "m_probe2");
    assert(concept != NULL);
    assert(float_eq(concept->activation, 2.0f / 3.0f));
    const SupervisedModule* sup = reactor_supervision_for("cognition");
    assert(sup != NULL);
    assert(sup->handler_calls >= 2);
    assert(sup->handler_failures == 1);
    long failures_after_mixed = sup->handler_failures;

    /* A drain of only malformed observations: no cycle, no change. */
    Observation bad2 = make_obs("m_probe2", 8, 3, 2000, 2.0f, 1.0f);
    bad2.magic = 0;
    assert(send_obs(&bad2) == 0);
    Observation bad3 = make_obs("m_probe2", 8, 4, 3000, 2.0f, 1.0f);
    bad3.modality = (ObservationModality)9;
    assert(send_obs(&bad3) == 0);
    assert(kernel_poll_once(0) == 0);
    assert(c->perceptions == perc_before + 1);
    assert(c->cycles == cycles_before + 1);
    assert(float_eq(find_concept(c, "m_probe2")->activation, 2.0f / 3.0f));
    sup = reactor_supervision_for("cognition");
    assert(sup != NULL);
    assert(sup->handler_failures == failures_after_mixed + 2);
    assert(sup->disabled == 0); /* two failures are below the threshold */

    kernel_shutdown();

    /* ---- Phase 3: reactor e2e, known sensor sequence (§5) ---- */
    register_and_connect(1);
    assert(harness_cognition_observations_ready() == 1);
    c = cognition_module_state();

    assert(sensor_register("e2e_probe", 200, stub_read, NULL) == AGI_OK);
    int e2e_id = sensor_id_by_name("e2e_probe");
    assert(e2e_id > 0);
    int wm_port = kernel_get_port("working_memory");
    assert(wm_port >= 0);
    assert(sensor_subscribe(e2e_id, wm_port, 0.5f) == AGI_OK);

    perc_before = c->perceptions;
    cycles_before = c->cycles;
    int episodic_before = episodic_memory_count(episodic_memory_module_state());

    /* Tick 1: stub 3.0. Four sourced sensors (three built-ins + stub)
     * each send one typed observation; one cycle consumes the drain. */
    stub_reading = 3.0f;
    fire_sensor_timer();
    assert(c->perceptions == perc_before + 4);
    assert(c->cycles == cycles_before + 1);
    assert(c->goal_count >= 1);
    assert(c->agency_actions == 1); /* first safe action on the same wake */
    concept = find_concept(c, "e2e_probe");
    assert(concept != NULL);
    assert(float_eq(concept->activation, 3.0f / 4.0f));
    assert(concept->last_observed == sensor_last_updated("e2e_probe"));
    assert(c->profile_total_us > 0);
    char trace[64];
    snprintf(trace, sizeof(trace), "sensor:e2e_probe=%g@%lld",
             (double)3.0f, (long long)sensor_last_updated("e2e_probe"));
    EpisodicMemoryState* em = episodic_memory_module_state();
    assert(episodic_memory_count(em) > episodic_before);
    assert(has_episode(em, "cognition", trace));
    assert(has_episode(em, "event_bus", trace));
    /* The Milestone A float path is intact alongside the typed path. */
    WorkingMemory* wm = working_memory_module_state();
    int found_wm = 0;
    for (int i = 0; i < wm->chunk_count; i++) {
        if (strcmp(wm->chunks[i].name, "sensor:sensors") == 0) found_wm = 1;
    }
    assert(found_wm);

    /* Tick 2: stub 1.0. Latest reading wins. */
    stub_reading = 1.0f;
    fire_sensor_timer();
    assert(c->perceptions == perc_before + 8);
    assert(c->cycles == cycles_before + 2);
    assert(float_eq(find_concept(c, "e2e_probe")->activation, 1.0f / 2.0f));
    assert(find_concept(c, "e2e_probe")->last_observed ==
           sensor_last_updated("e2e_probe"));

    /* Determinism: reset the cognitive state and replay the identical
     * stub sequence. Same perception/cycle deltas, same activation. */
    init_cognition_side();
    c = cognition_module_state();
    perc_before = c->perceptions;
    cycles_before = c->cycles;
    stub_reading = 3.0f;
    fire_sensor_timer();
    assert(c->perceptions == perc_before + 4);
    assert(c->cycles == cycles_before + 1);
    assert(float_eq(find_concept(c, "e2e_probe")->activation, 3.0f / 4.0f));
    stub_reading = 1.0f;
    fire_sensor_timer();
    assert(c->perceptions == perc_before + 8);
    assert(c->cycles == cycles_before + 2);
    assert(float_eq(find_concept(c, "e2e_probe")->activation, 1.0f / 2.0f));

    kernel_shutdown();

    /* ---- Phase 4: decoupling + restart restoration ---- */
    register_and_connect(0);
    const HarnessState* wiring = harness_state();
    assert(wiring->connected);
    assert(wiring->handlers_installed == 4);
    assert(wiring->errors == 0);
    assert(harness_cognition_observations_ready() == 0);

    /* A failed cognition install leaves the sensor timer armed
     * (design §13 risk 3). */
    assert(harness_start_periodic_sensors() == 0);
    harness_stop_periodic_sensors();

    /* The float path still works while typed delivery is off. */
    assert(sensor_register("g_probe", 201, stub_read, NULL) == AGI_OK);
    int g_id = sensor_id_by_name("g_probe");
    assert(g_id > 0);
    wm_port = kernel_get_port("working_memory");
    assert(sensor_subscribe(g_id, wm_port, 0.5f) == AGI_OK);
    int wm_before = wm_count(working_memory_module_state());
    stub_reading = 2.0f;
    fire_sensor_timer();
    assert(wm_count(working_memory_module_state()) > wm_before);

    /* Register cognition now; restore installs the handler. */
    KernelModule cog_mod = {0};
    cog_mod.run_autonomous = cognition_run;
    assert(kernel_register_module("cognition", &cog_mod) >= 0);
    kernel_set_module_state("cognition", cognition_module_state());
    init_cognition_side();
    c = cognition_module_state();
    assert(harness_restore_cognition_handler() == 0);
    assert(harness_cognition_observations_ready() == 1);
    perc_before = c->perceptions;
    stub_reading = 2.0f;
    fire_sensor_timer();
    assert(c->perceptions > perc_before);
    assert(find_concept(c, "g_probe") != NULL);

    /* Handler loss: restore reinstalls it and readiness returns. */
    assert(kernel_set_module_handler("cognition", reject_handler) == 0);
    assert(harness_restore_cognition_handler() == 0);
    assert(harness_cognition_observations_ready() == 1);
    perc_before = c->perceptions;
    fire_sensor_timer();
    assert(c->perceptions > perc_before);

    /* Module gone: restore fails, readiness clears, and the sensor
     * timer is still armable — the Milestone A driver is untouched. */
    assert(kernel_unregister_module("cognition") == 0);
    assert(harness_restore_cognition_handler() == -1);
    assert(harness_cognition_observations_ready() == 0);
    assert(harness_start_periodic_sensors() == 0);
    harness_stop_periodic_sensors();

    /* Gate check: with cognition re-registered but the handler NOT
     * restored, a timer tick sends no observation. */
    memset(&cog_mod, 0, sizeof(cog_mod));
    cog_mod.run_autonomous = cognition_run;
    assert(kernel_register_module("cognition", &cog_mod) >= 0);
    kernel_set_module_state("cognition", cognition_module_state());
    cognition_init(c);
    attention_init(attention_module_state());
    perc_before = c->perceptions;
    fire_sensor_timer();
    assert(c->perceptions == perc_before);
    assert(find_concept(c, "g_probe") == NULL);
    assert(harness_restore_cognition_handler() == 0);
    assert(harness_cognition_observations_ready() == 1);
    fire_sensor_timer();
    assert(c->perceptions > perc_before);
    assert(find_concept(c, "g_probe") != NULL);

    /* Periodic timer wakeups run agency work even when no new observation
     * arrives. The handler accepts only the private timer signal from the
     * timer service (system fallback in this isolated test harness). */
    cognition_init(c);
    attention_init(attention_module_state());
    cognition_perceive(c, "agency causes initiative");
    cognition_cycle(c);
    assert(c->goal_count == 1 && c->agency_enabled == 1);
    assert(harness_start_periodic_agency() == 0);
    uint32_t agency_payload = COGNITION_AGENCY_TIMER_MAGIC;
    assert(kernel_send(-1, "cognition", &agency_payload,
                       sizeof(agency_payload), MSG_TIMER) == 0);
    assert(kernel_poll_once(0) == 0);
    assert(c->agency_actions == 1 && c->plans[0].current_step == 1);
    assert(kernel_send(-1, "cognition", &agency_payload,
                       sizeof(agency_payload), MSG_TIMER) == 0);
    assert(kernel_poll_once(0) == 0);
    assert(c->agency_actions == 2 && c->plans[0].status == 2);
    harness_stop_periodic_agency();

    /* Multi-hop caller: direct consult cannot verify dog is_a animal
     * (no direct assertion); the chain consult over ACCEPTED hops
     * must find it, import the conclusion, and count exactly once.
     * A query with no chain abstains and imports nothing. */
    {
        assert(kg_init() == 0);
        const char* hops[2][2] = {{"dog", "mammal"}, {"mammal", "animal"}};
        for (int i = 0; i < 2; i++) {
            Assertion a;
            memset(&a, 0, sizeof(a));
            strcpy(a.subject, hops[i][0]);
            strcpy(a.predicate, "is_a");
            strcpy(a.object, hops[i][1]);
            a.category = ASSERT_INTERPRETIVE;
            a.source_type = SRC_TEXT_PARSE;
            strcpy(a.source_id, "multihop-fixture");
            strcpy(a.method, "fixture");
            a.episode_id = -1;
            a.confidence = 0.95f;
            a.status = ASSERT_ACCEPTED;
            a.supersedes_id = -1;
            a.retracts_id = -1;
            assert(kg_seed_accepted(&a) > 0);
        }
        cognition_init(c);
        long attempts0 = cognition_chain_consult_attempts();
        long found0 = cognition_chain_consult_found();
        long abstained0 = cognition_chain_consult_abstained();
        assert(cognition_queue_knowledge_query_for_ask(
                   "dog", "is_a", "animal") == 0);
        assert(cognition_queue_knowledge_query_for_ask(
                   "dog", "is_a", "plant") == 0);
        for (int i = 0; i < 4; i++) cognition_cycle(c);
        assert(cognition_chain_consult_attempts() == attempts0 + 2);
        assert(cognition_chain_consult_found() == found0 + 1);
        assert(cognition_chain_consult_abstained() == abstained0 + 1);
        /* Deliberation caller: the unverified batch shared one bounded
         * hop budget; allocation and spent are accounted, and the
         * found 2-hop chain spent at least its hops. */
        assert(cognition_deliberation_allocated() > 0);
        assert(cognition_deliberation_spent() >= 2);
        assert(cognition_deliberation_spent() <=
               cognition_deliberation_allocated());
        int imported = 0;
        for (int i = 0; i < c->hypo_count; i++)
            if (strcmp(c->hypotheses[i].hypothesis,
                       "dog is_a animal") == 0) imported = 1;
        assert(imported);
        for (int i = 0; i < c->hypo_count; i++)
            assert(strcmp(c->hypotheses[i].hypothesis,
                          "dog is_a plant") != 0);
    }

    /* Causal caller: recorded intervention samples propose a
     * PROPOSED-only edge; an unrecorded pair abstains honestly. */
    {
        const char* names[2] = {"rain_c", "wet_c"};
        for (int i = 0; i < 8; i++) {
            /* do(rain=1) -> wet; do(rain=0) -> dry */
            assert(cognition_causal_record(names, 2, 0x3u, 0) == 0);
            assert(cognition_causal_record(names, 2, 0x0u, 0) == 0);
        }
        CognitionCausalAnswer ca;
        long q0 = cognition_causal_queries();
        assert(cognition_causal_query("rain_c", "wet_c", &ca) == 0);
        assert(ca.proposed == 1 && ca.abstained == 0);
        assert(cognition_causal_query("rain_c", "snow_c", &ca) == 0);
        assert(ca.proposed == 0 && ca.abstained == 1);
        assert(cognition_causal_queries() == q0 + 2);
        assert(cognition_causal_record(names, 2, 0x3u, 5) == -1);
    }

    kernel_shutdown();
    printf("test_cognition_observation: OK\n");
    return 0;
}
