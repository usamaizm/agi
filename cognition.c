#include "cognition.h"
#include "action_gateway.h"
#include "clock.h"
#include "module.h"
#include "module_registry.h"
#include "memory_safety.h"
#include "attention.h"
#include "cognition_focus.h"
#include "working_memory.h"
#include "semantic_web.h"
#include "episodic_memory.h"
#include "event_bus.h"
#include "counter_factual.h"
#include "curiosity.h"
#include "persistence.h"
#include "memory.h"
#include "observation.h"
#include "theory_of_mind.h"
/* Milestone D: the outcome router scores predictions and applies the
 * credit-assignment rules through the learning store, the bridge
 * (the single experience entry point), metacognition (the open
 * prediction table and the calibration forward), and curiosity
 * (the UCB reward). */
#include "learning.h"
#include "learning_bridge.h"
#include "metacognition.h"
#include "reasoning.h"
#include "semantic_tx_conclusion.h"
#include "knowledge_graph.h"
#include "ttc.h"
#include "causal_discovery.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <limits.h>
#include <time.h>

static Cognition cognition_state = {0};

typedef struct {
    PermissionManager permissions;
    SandboxPolicy sandbox;
    ApprovalManager approvals;
    CircuitBreaker circuit;
    RateLimiter limiter;
    TraceContext trace;
    ActionGateway gateway;
    uint64_t now_ms;
    int initialized;
} CognAgencyGatewayState;

static CognAgencyGatewayState cognition_agency_gateway_state;

static int cognition_agency_gateway_init(void) {
    CognAgencyGatewayState* state = &cognition_agency_gateway_state;
    memset(state, 0, sizeof(*state));
    permission_manager_init(&state->permissions);
    if (permission_manager_set(&state->permissions, PERMISSION_WRITE,
                               "cognition:episodic-memory", true) < 0 ||
        permission_manager_set(&state->permissions, PERMISSION_READ,
                               "cognition:local-knowledge", true) < 0)
        return -1;
    sandbox_policy_init(&state->sandbox, &state->permissions);
    approval_manager_init(&state->approvals);
    int64_t now = clock_now_ms();
    state->now_ms = now > 0 ? (uint64_t)now : 0;
    if (!circuit_breaker_init(&state->circuit, 3, 5000) ||
        !rate_limiter_init(&state->limiter, 128.0, 8.0, state->now_ms) ||
        !trace_context_init(&state->trace, "cognition-agency"))
        return -1;
    /* Idempotency limitation: the gateway is initialized with a NULL
     * IdempotencyStore, so gateway-level durable idempotency is NOT
     * engaged for these internal actions. The record executor's
     * episodic-memory scan is duplicate suppression only; it is not a
     * durable journal across process restart, persistence failure, or
     * retry boundaries. Do not imply the gateway supplies durable
     * idempotency here. */
    action_gateway_init(&state->gateway, &state->permissions,
                        &state->sandbox, &state->approvals,
                        &state->circuit, &state->limiter, NULL,
                        &state->trace, &state->now_ms);
    state->initialized = 1;
    return 0;
}

/* Milestone B: per-source replay/stale detection for typed
 * observations. File-static by design (design §6): not part of the
 * Cognition struct, so the persistence format does not change. The
 * table resets only on process restart; cognition_init deliberately
 * does not touch it, so a supervised module restart cannot turn a
 * live sensor stream into replays. One entry per sensor slot
 * (Sensor[8]); a ninth distinct source is rejected, never evicted. */
#define COGNITION_OBS_DEDUP_SLOTS 8

typedef struct {
    char source[OBSERVATION_SOURCE_MAX];
    uint32_t last_seq;
    int64_t last_ms;
    uint32_t dropped;
    int used;
} CognitionObsDedup;

static CognitionObsDedup obs_dedup[COGNITION_OBS_DEDUP_SLOTS];

/* Milestone D: the pending prediction's identity. File-static by
 * design (design §12): not part of the Cognition struct, so the
 * persistence format does not change. The prediction id is observed
 * by metacognition at creation; the from/to copies let the outcome
 * router find the scored relation without re-parsing the prediction
 * string. A prediction id of 0 means no prediction is pending in
 * the router's view. */
static long cognition_next_prediction_id = 1;
static long cognition_pending_prediction_id = 0;
static char cognition_pending_from[24] = {0};
static char cognition_pending_to[24] = {0};
/* Outcomes that could not be fully applied after scoring (a step
 * after the score failed). Counted, never fatal, never rolls back
 * the score. Read by tests via cognition_outcome_failures(). */
static long cognition_outcome_failure_count = 0;

long cognition_outcome_failures(void) {
    return cognition_outcome_failure_count;
}

static CognitionObsDedup* obs_dedup_lookup(const char* source, int create) {
    for (int i = 0; i < COGNITION_OBS_DEDUP_SLOTS; i++) {
        if (obs_dedup[i].used && strcmp(obs_dedup[i].source, source) == 0)
            return &obs_dedup[i];
    }
    if (!create) return NULL;
    for (int i = 0; i < COGNITION_OBS_DEDUP_SLOTS; i++) {
        if (!obs_dedup[i].used) {
            memset(&obs_dedup[i], 0, sizeof(obs_dedup[i]));
            safe_strcpy(obs_dedup[i].source, source, sizeof(obs_dedup[i].source));
            obs_dedup[i].used = 1;
            return &obs_dedup[i];
        }
    }
    return NULL;
}

int cognition_observation_dropped(const char* source) {
    if (!source) return -1;
    CognitionObsDedup* entry = obs_dedup_lookup(source, 0);
    return entry ? (int)entry->dropped : -1;
}

/* Milestone C: names of sensors that arrived via typed observations
 * (Milestone B intake). Promotion only considers concepts whose name is
 * in this set, so text-derived PERCEPT_EVENT concepts can never
 * promote. File-static; Concept gains no fields, so the persistence
 * format is unchanged. */
#define COGNITION_SENSOR_SEEN_MAX 32
static char sensor_seen_names[COGNITION_SENSOR_SEEN_MAX][OBSERVATION_SOURCE_MAX];
static int sensor_seen_count = 0;

static void cognition_note_sensor_source(const char* source) {
    if (!source || source[0] == '\0') return;
    for (int i = 0; i < sensor_seen_count; i++)
        if (strcmp(sensor_seen_names[i], source) == 0) return;
    if (sensor_seen_count >= COGNITION_SENSOR_SEEN_MAX) return;
    safe_strcpy(sensor_seen_names[sensor_seen_count], source,
                OBSERVATION_SOURCE_MAX);
    sensor_seen_count++;
}

static int cognition_is_sensor_source(const char* name) {
    if (!name) return 0;
    for (int i = 0; i < sensor_seen_count; i++)
        if (strcmp(sensor_seen_names[i], name) == 0) return 1;
    return 0;
}

void cognition_init(void* state) {
    Cognition* c = (Cognition*)state;
    if (!c) return;
    memset(c, 0, sizeof(Cognition));
    c->curiosity_level = 0.5f;
    c->learning_rate = 0.1f;
    c->prediction_accuracy = -1.0f;
    c->predictions_scored = 0;
    c->predictions_correct = 0;
    c->prediction_pending = false;
    c->perceptions = 0;
    c->observation_pending = false;
    c->appreciation = 0.5f;
    c->cycles = 0;
    c->agency_enabled = 0;
    c->agency_paused = 0;
    c->agency_budget = 0;
    c->agency_actions = 0;
    /* Return ignored deliberately: on init failure `initialized`
     * stays 0 and every agency action is denied (fail-closed). */
    (void)cognition_agency_gateway_init();
}

static void add_concept(Cognition* c, const char* name, PerceptType type) {
    if (!c || !name || name[0] == '\0' ||
        c->concept_count < 0 || c->concept_count >= MAX_CONCEPTS) return;
    for (int i = 0; i < c->concept_count; i++) {
        if (strcmp(c->concepts[i].name, name) == 0) {
            c->concepts[i].activation = fminf(1.0f, c->concepts[i].activation + 0.2f);
            c->concepts[i].last_observed = c->cycles;
            return;
        }
    }
    safe_strcpy(c->concepts[c->concept_count].name, name, sizeof(c->concepts[c->concept_count].name));
    c->concepts[c->concept_count].type = type;
    c->concepts[c->concept_count].activation = 0.5f;
    c->concepts[c->concept_count].last_observed = c->cycles;
    c->concept_count++;
}

static void add_relation(Cognition* c, const char* from, const char* to, float strength, const char* type) {
    if (!c || !from || !to || !type || from[0] == '\0' || to[0] == '\0' ||
        c->relation_count < 0 || c->relation_count > MAX_RELATIONS) return;
    if (c->relation_count >= MAX_RELATIONS) {
        for (int i = 0; i < c->relation_count; i++) {
            if (strcmp(c->relations[i].from, from) == 0 && strcmp(c->relations[i].to, to) == 0) {
                if (c->relations[i].observed < INT_MAX) c->relations[i].observed++;
                return;
            }
        }
        return;
    }
    for (int i = 0; i < c->relation_count; i++) {
        if (strcmp(c->relations[i].from, from) == 0 && strcmp(c->relations[i].to, to) == 0) {
            if (c->relations[i].observed < INT_MAX) c->relations[i].observed++;
            return;
        }
    }
    safe_strcpy(c->relations[c->relation_count].from, from, sizeof(c->relations[c->relation_count].from));
    safe_strcpy(c->relations[c->relation_count].to, to, sizeof(c->relations[c->relation_count].to));
    c->relations[c->relation_count].strength = strength;
    safe_strcpy(c->relations[c->relation_count].type, type, sizeof(c->relations[c->relation_count].type));
    c->relations[c->relation_count].observed = 1;
    c->relation_count++;
}

static void add_hypothesis(Cognition* c, const char* hyp, float conf) {
    (void)conf;
    if (!c || !hyp || hyp[0] == '\0' || !isfinite(conf) ||
        c->hypo_count < 0 || c->hypo_count >= MAX_HYPOS) return;
    for (int i = 0; i < c->hypo_count; i++) {
        if (strcmp(c->hypotheses[i].hypothesis, hyp) == 0) {
            return;
        }
    }
    safe_strcpy(c->hypotheses[c->hypo_count].hypothesis, hyp, sizeof(c->hypotheses[c->hypo_count].hypothesis));
    c->hypotheses[c->hypo_count].confidence = 0.5f; /* untested prior */
    c->hypotheses[c->hypo_count].supporting = 0;
    c->hypotheses[c->hypo_count].contradicting = 0;
    c->hypotheses[c->hypo_count].created = c->cycles;
    c->hypotheses[c->hypo_count].tested = 0;
    c->hypo_count++;
}

void cognition_process_with_attention(Cognition* c, const char* input) {
    if (!c || !input) return;
    AttentionState* attn = attention_module_state();
    if (!attn) return;

    char buf[256];
    safe_strcpy(buf, input, sizeof(buf));
    char* word = strtok(buf, " \t\n");
    while (word) {
        float novelty = 0.5f;
        for (int i = 0; i < c->concept_count; i++) {
            if (strcmp(c->concepts[i].name, word) == 0) {
                novelty = 1.0f - c->concepts[i].activation;
                break;
            }
        }
        attention_bottom_up(attn, word, novelty, 0.3f);
        word = strtok(NULL, " \t\n");
    }

    const char* spotlight[8];
    int sc = attention_get_spotlight(attn, spotlight, 8);
    for (int i = 0; i < sc; i++) {
        for (int j = 0; j < c->concept_count; j++) {
            if (strcmp(c->concepts[j].name, spotlight[i]) == 0) {
                c->concepts[j].activation = fminf(1.0f, c->concepts[j].activation + 0.15f);
            }
        }
    }
}

static CognitionFocusWorkspace cognition_focus_ws;
static int cognition_focus_ready;

int cognition_focus_count(void) {
    return cognition_focus_ready ? cognition_focus_workspace_count(&cognition_focus_ws) : 0;
}

const char* cognition_focus_name(int index) {
    if (!cognition_focus_ready) return NULL;
    const CognitionFocusEntry* e = cognition_focus_at(&cognition_focus_ws, index);
    return e ? e->name : NULL;
}

void cognition_update_working_memory(Cognition* c) {
    if (!c || c->concept_count < 0 || c->concept_count > MAX_CONCEPTS) return;
    WorkingMemory* wm = working_memory_module_state();
    if (!wm) return;
    if (!cognition_focus_ready) {
        cognition_focus_init(&cognition_focus_ws);
        cognition_focus_ready = 1;
    }
    /* Attention gates the memory write: only the capacity-limited
     * focus (contrast salience + inhibition of return) is admitted
     * as working-memory chunks. Relevance/urgency are fixed caller
     * values for now, not goal-derived (docs/COGNITION_FOCUS.md). */
    CognitionFocusCandidate bids[MAX_CONCEPTS];
    int bid_count = 0;
    for (int i = 0; i < c->concept_count; i++) {
        float act = c->concepts[i].activation;
        if (!(act > 0.4f) || act > 1.0f || !c->concepts[i].name[0]) continue;
        CognitionFocusCandidate* b = &bids[bid_count++];
        memset(b, 0, sizeof(*b));
        safe_strcpy(b->name, c->concepts[i].name, sizeof(b->name));
        b->activation = act;
        b->novelty = 1.0f - act;
        b->relevance = 0.5f;
        b->urgency = 0.3f;
    }
    uint64_t tick = c->cycles > 0 ? (uint64_t)c->cycles : cognition_focus_ws.last_tick + 1;
    if (tick < cognition_focus_ws.last_tick) tick = cognition_focus_ws.last_tick;
    int admitted = cognition_focus_select(&cognition_focus_ws, bids, bid_count, 0.35f, tick);
    if (admitted > 0) {
        for (int i = 0; i < admitted; i++) {
            const CognitionFocusEntry* e = cognition_focus_at(&cognition_focus_ws, i);
            if (e) wm_add_chunk(wm, e->name, e->score);
        }
    }
    wm_add_phonological(wm, c->last_observation);
    wm_rehearse(wm);
}

void cognition_record_episodic(Cognition* c, const char* event, float significance) {
    (void)c;
    if (!event) return;
    EpisodicMemoryState* em = episodic_memory_module_state();
    if (em) episodic_memory_record(em, "cognition", event, significance);
    MemoryState* memory = memory_module_state();
    if (memory) memory_store(memory, event, MEMORY_STM, significance);
}

void cognition_generate_counterfactuals(Cognition* c) {
    if (!c) return;
    CounterFactualState* cs = counter_factual_module_state();
    if (!cs || c->relation_count < 0 || c->relation_count > MAX_RELATIONS) return;

    for (int i = 0; i < c->relation_count && i < 3; i++) {
        if (strcmp(c->relations[i].type, "causal") == 0) {
            int idx = counter_factual_generate_from_relation(cs, c->relations[i].from, c->relations[i].to);
            (void)idx; /* usefulness needs a prediction-specific outcome */
        }
    }
}

void cognition_drive_curiosity(Cognition* c) {
    if (!c) return;
    curiosity_state* cs = curiosity_get();
    if (!cs) return;

    /* Milestone D: tick the UCB state on the cognition cycle.
     * Terminal mode never runs the module run functions, so without
     * this the curiosity tick (and its drive-level update) would
     * never fire there. */
    curiosity_tick();
    c->curiosity_level = fminf(1.0f, fmaxf(0.0f, cs->drive_level));
    if (c->cycles % 3 == 0 && cs->known_count > 0) {
        int idx = curiosity_select_ucb(cs);
        if (idx >= 0 && idx < cs->known_count) {
            float gain = curiosity_compute_info_gain(cs, cs->known[idx].word);
            if (isfinite(gain) && gain > 0.0f)
                c->curiosity_level = fminf(1.0f, c->curiosity_level + gain * 0.1f);
        }
    }
}

void cognition_perceive(Cognition* c, const char* input) {
    if (!c || !input || c->concept_count < 0 ||
        c->concept_count > MAX_CONCEPTS || c->relation_count < 0 ||
        c->relation_count > MAX_RELATIONS) return;
    clock_t started = clock();
    safe_strcpy(c->last_observation, input, sizeof(c->last_observation));
    if (c->perceptions < INT_MAX) ++c->perceptions;
    c->observation_pending = true;

    cognition_process_with_attention(c, input);

    char cause[32] = {0}, effect[32] = {0};
    if (sscanf(input, "%31s causes %31s", cause, effect) == 2) {
        add_concept(c, cause, PERCEPT_EVENT);
        add_concept(c, effect, PERCEPT_EVENT);
        add_relation(c, cause, effect, 0.5f, "causal");

        for (int i = 0; i < c->relation_count; ++i) {
            if (strcmp(c->relations[i].to, cause) == 0 &&
                strcmp(c->relations[i].type, "causal") == 0) {
                char hyp[64] = {0};
                safe_snprintf(hyp, sizeof(hyp), "%s causes %s (via %s)",
                              c->relations[i].from, effect, cause);
                add_hypothesis(c, hyp, 0.5f);
            }
        }
    } else if (strstr(input, " is ")) {
        char obj[32] = {0}, prop[32] = {0};
        if (sscanf(input, "%31s is %31s", obj, prop) == 2) {
            add_concept(c, obj, PERCEPT_OBJECT);
            add_concept(c, prop, PERCEPT_EVENT);
            add_relation(c, obj, prop, 0.5f, "property");
        }
    }
    c->profile_perceive_us =
        (long)((clock() - started) * 1000000 / CLOCKS_PER_SEC);
}

/* Find the concept named `name`, or create it with exactly the given
 * activation and measurement time. Unlike add_concept(), this never
 * adds +0.2f to an existing concept: the latest reading wins
 * (design §6). Returns NULL when the concept table is full; the
 * caller still counts the perception (the observation was valid). */
static Concept* cognition_find_or_create_sensor_concept(Cognition* c,
        const char* name, float activation, int64_t measured_ms) {
    for (int i = 0; i < c->concept_count; i++) {
        if (strcmp(c->concepts[i].name, name) == 0) {
            c->concepts[i].type = PERCEPT_EVENT;
            c->concepts[i].activation = activation;
            c->concepts[i].last_observed = (long)measured_ms;
            return &c->concepts[i];
        }
    }
    if (c->concept_count >= MAX_CONCEPTS) return NULL;
    Concept* concept = &c->concepts[c->concept_count++];
    safe_strcpy(concept->name, name, sizeof(concept->name));
    concept->type = PERCEPT_EVENT;
    concept->activation = activation;
    concept->last_observed = (long)measured_ms;
    return concept;
}

void cognition_perceive_observation(Cognition* c, const Observation* obs) {
    if (!c || !obs) return;
    /* Milestone D5: score the pending prediction against this typed
     * observation before perceiving it, so the cycle that follows
     * (cognition_run -> cognition_cycle -> cognition_act) creates
     * the next prediction from this observation instead of being
     * blocked by the stale pending one. Exact source-name match
     * against the pending consequent only; the trace string below
     * is never parsed back (text firewall). A non-matching source
     * leaves the prediction pending: a sensor reading cannot
     * express negation, so absence is never scored as incorrect.
     * The result is deliberately ignored here: scoring failure is
     * "no outcome recorded", never a perception failure. */
    (void)cognition_score_observation_outcome(c, obs);
    cognition_note_sensor_source(obs->source);
    clock_t started = clock();
    /* Activation is the same bounded salience proxy the working-memory
     * path already uses (working_memory.c): v/(1+v) for v > 0, else
     * 0.1f. Sign and magnitude beyond the squash are not preserved in
     * the concept; the raw value survives only in the episodic trace
     * below and transiently in the message. */
    float activation = obs->value > 0.0f ? obs->value / (1.0f + obs->value) : 0.1f;
    if (!isfinite(activation)) activation = 0.1f;
    cognition_find_or_create_sensor_concept(c, obs->source, activation,
                                            obs->measured_ms);
    /* Canonical trace string: bookkeeping only. It feeds the cycle's
     * episodic record and the phonological loop exactly as a typed
     * line does today. It is never parsed back into concepts, and no
     * sensor value is ever rendered into a string for
     * cognition_perceive() — the text firewall (design §3.3). */
    char trace[64];
    safe_snprintf(trace, sizeof(trace), "sensor:%s=%g@%lld",
                  obs->source, (double)obs->value,
                  (long long)obs->measured_ms);
    safe_strcpy(c->last_observation, trace, sizeof(c->last_observation));
    if (c->perceptions < INT_MAX) ++c->perceptions;
    c->observation_pending = true;

    /* Same attention feed as the text path (cognition.c
     * cognition_process_with_attention): bottom-up salience from the
     * concept name, then the same spotlight application (+0.15 for
     * spotlighted concepts). No new attention semantics are invented.
     * Note the spotlight can lift a very small reading's activation
     * by +0.15; that is the inherited text-path rule, not a B
     * invention (see tests/test_cognition_observation.c). */
    AttentionState* attn = attention_module_state();
    if (attn) {
        attention_bottom_up(attn, obs->source, 1.0f - activation, 0.3f);
        const char* spotlight[8];
        int sc = attention_get_spotlight(attn, spotlight, 8);
        for (int i = 0; i < sc; i++) {
            for (int j = 0; j < c->concept_count; j++) {
                if (strcmp(c->concepts[j].name, spotlight[i]) == 0) {
                    c->concepts[j].activation =
                        fminf(1.0f, c->concepts[j].activation + 0.15f);
                }
            }
        }
    }

    /* Per-observation audit trail (design §4). The bus already maps
     * MSG_NOTIFY to this type; the explicit publish is the typed
     * path's own record, one per accepted observation. */
    EventBusState* bus = event_bus_module_state();
    if (bus) {
        event_bus_publish(bus, EVENT_BUS_PERCEPT_RECEIVED, "cognition", trace);
    }
    c->profile_perceive_us =
        (long)((clock() - started) * 1000000 / CLOCKS_PER_SEC);
}

/* Typed text utterances (io -> cognition). File-static dedup and
 * accepted count, like the sensor dedup table: process-lifetime,
 * not persisted, reset only on process restart. A replayed or
 * stale seq is rejected, so one utterance is perceived exactly
 * once even if a producer retries. */
static uint32_t text_obs_last_seq = 0;
static int64_t text_obs_last_ms = 0;
static long text_obs_accepted = 0;

long cognition_text_observations_accepted(void) {
    return text_obs_accepted;
}

static int cognition_handle_text_observation(const Message* msg) {
    /* Authenticate the producer port, not the payload's source
     * string (the sensor-observation rule): only io may utter. */
    PortManager* pm = get_port_manager();
    int io_port = pm ? port_find(pm, "io") : -1;
    if (io_port < 0 || msg->from_port != io_port) return -1;

    TextObservation obs_copy;
    memcpy(&obs_copy, msg->data, sizeof(obs_copy));
    const TextObservation* obs = &obs_copy;
    if (obs->magic != OBSERVATION_MAGIC || obs->modality != OBS_TEXT ||
        obs->reserved != 0 || obs->seq == 0 || obs->measured_ms <= 0) {
        return -1;
    }
    /* Source is exactly "io", zero-padded; text is exactly
     * text_len bytes, NUL-terminated, zero-padded, no embedded NUL.
     * Anything else is malformed, never partially applied. */
    if (strcmp(obs->source, "io") != 0) return -1;
    for (size_t i = 3; i < sizeof(obs->source); ++i)
        if (obs->source[i] != '\0') return -1;
    if (obs->text_len == 0 || obs->text_len >= TEXT_OBSERVATION_TEXT_MAX)
        return -1;
    if (obs->text[obs->text_len] != '\0' ||
        memchr(obs->text, '\0', obs->text_len) != NULL) return -1;
    for (size_t i = (size_t)obs->text_len + 1; i < sizeof(obs->text); ++i)
        if (obs->text[i] != '\0') return -1;
    if (obs->seq <= text_obs_last_seq ||
        obs->measured_ms < text_obs_last_ms) {
        return -1; /* replay, conflicting seq, or stale */
    }
    Cognition* c = cognition_module_state();
    if (!c || c->concept_count < 0 || c->concept_count > MAX_CONCEPTS ||
        c->relation_count < 0 || c->relation_count > MAX_RELATIONS) {
        return -1;
    }
    text_obs_last_seq = obs->seq;
    text_obs_last_ms = obs->measured_ms;
    /* The same perception the REPL's direct call performed: one
     * cognition_perceive over the exact line, nothing added. The
     * mailbox drain's cognition_run then cycles once (the sensor
     * precedent); the REPL must not perceive or cycle again. */
    cognition_perceive(c, obs->text);
    if (text_obs_accepted < LONG_MAX) ++text_obs_accepted;
    return 0;
}

int cognition_handle_message(const Message* msg) {
    /* Periodic local initiative wakeups share the cognition mailbox but
     * are accepted only from the timer module (or the system fallback in
     * isolated harnesses) and carry an exact private magic payload. */
    if (msg && msg->type == MSG_TIMER && msg->size == sizeof(uint32_t)) {
        PortManager* pm = get_port_manager();
        int timer_port = pm ? port_find(pm, "timer") : -1;
        if ((timer_port >= 0 && msg->from_port != timer_port) ||
            (timer_port < 0 && msg->from_port != -1)) return -1;
        uint32_t magic = 0;
        memcpy(&magic, msg->data, sizeof(magic));
        return magic == COGNITION_AGENCY_TIMER_MAGIC ? 0 : -1;
    }
    /* Typed text utterance: exact TextObservation size selects the
     * io -> cognition contract; every other size falls through to
     * the sensor validation matrix below, unchanged. */
    if (msg && msg->type == MSG_OBSERVATION &&
        msg->size == sizeof(TextObservation)) {
        return cognition_handle_text_observation(msg);
    }
    /* Validation matrix (design §3.3). Any failure returns -1: a
     * supervised failure under the §7 rule, with no cycle and no
     * state change. The handler never partially applies an
     * observation. */
    if (!msg || msg->type != MSG_OBSERVATION ||
        msg->size != sizeof(Observation)) {
        return -1;
    }
    /* Observations are a sensor-only protocol. Router rules are still
     * advisory during migration, so authenticate the producer at the
     * handler boundary instead of trusting the payload's source string. */
    PortManager* pm = get_port_manager();
    int sensors_port = pm ? port_find(pm, "sensors") : -1;
    if (sensors_port < 0 || msg->from_port != sensors_port) return -1;

    /* Copy out of the payload (the sensors pattern) rather than
     * casting the byte array: the copy is alignment-safe on every
     * target the repo builds for. */
    Observation obs_copy;
    memcpy(&obs_copy, msg->data, sizeof(obs_copy));
    const Observation* obs = &obs_copy;
    if (obs->magic != OBSERVATION_MAGIC || obs->modality != OBS_SENSOR) {
        return -1;
    }
    if (obs->source[0] == '\0' ||
        memchr(obs->source, '\0', sizeof(obs->source)) == NULL) {
        return -1;
    }
    if (obs->sensor_id < 0) return -1;
    if (!isfinite(obs->value) || !isfinite(obs->precision) ||
        obs->precision < 0.0f) {
        return -1;
    }
    if (obs->measured_ms <= 0 || obs->seq == 0) return -1;
    CognitionObsDedup* entry = obs_dedup_lookup(obs->source, 1);
    if (!entry) return -1; /* dedup table full for an unknown source */
    if (obs->seq <= entry->last_seq || obs->measured_ms < entry->last_ms) {
        return -1; /* replay, conflicting seq, or stale */
    }
    if (obs->seq - entry->last_seq > 1) {
        entry->dropped += obs->seq - entry->last_seq - 1;
    }
    entry->last_seq = obs->seq;
    entry->last_ms = obs->measured_ms;
    cognition_perceive_observation(cognition_module_state(), obs);
    return 0;
}

void cognition_learn(Cognition* c) {
    if (!c || c->concept_count <= 0 || c->concept_count > MAX_CONCEPTS) return;

    /* Repeated cycles are not independent evidence. Do not silently increase
     * relation strength or hypothesis confidence just because time passed. */
    int best = 0;
    for (int i = 1; i < c->concept_count; ++i) {
        if (c->concepts[i].activation > c->concepts[best].activation) best = i;
    }
    curiosity_state* cs = curiosity_get();
    if (cs) {
        /* Register an exploration candidate; do not count repeated cycles
         * as newly acquired knowledge or increase confidence without evidence. */
        curiosity_register_option(cs, c->concepts[best].name);
    }
}

void cognition_reason(Cognition* c) {
    if (!c || c->relation_count < 0 || c->relation_count > MAX_RELATIONS) return;
    int inferences = 0;
    for (int i = 0; i < c->relation_count && inferences < 3; ++i) {
        const Relation* left = &c->relations[i];
        if (strcmp(left->type, "causal") != 0 ||
            !isfinite(left->strength) || left->strength <= 0.0f) continue;
        for (int j = 0; j < c->relation_count && inferences < 3; ++j) {
            const Relation* right = &c->relations[j];
            if (strcmp(left->to, right->from) != 0 ||
                strcmp(right->type, "causal") != 0 ||
                !isfinite(right->strength) || right->strength <= 0.0f) continue;

            int found = 0;
            for (int k = 0; k < c->relation_count; ++k) {
                if (strcmp(c->relations[k].from, left->from) == 0 &&
                    strcmp(c->relations[k].to, right->to) == 0) {
                    found = 1;
                    break;
                }
            }
            if (found) continue;

            float strength = fminf(1.0f,
                fmaxf(0.0f, left->strength * right->strength * 0.9f));
            if (strength <= 0.0f) continue;
            add_relation(c, left->from, right->to, strength, "inferred");

            EpisodicMemoryState* em = episodic_memory_module_state();
            if (em) {
                char event[128];
                safe_snprintf(event, sizeof(event), "inferred: %s -> %s",
                              left->from, right->to);
                episodic_memory_record(em, "reasoning", event, strength);
            }
            ++inferences;
        }
    }
}

int cognition_agency_deliberate(const Cognition* c, CognAgencyDeliberation* result) {
    if (!c || !result || c->concept_count < 0 ||
        c->concept_count > MAX_CONCEPTS || c->goal_count < 0 ||
        c->goal_count > MAX_PLANS) return -1;

    memset(result, 0, sizeof(*result));
    result->selected_index = -1;
    result->runner_up_index = -1;
    result->reason = COG_AGENCY_DELIBERATION_NO_CANDIDATE;

    for (int i = 0; i < c->concept_count; ++i) {
        const Concept* concept = &c->concepts[i];
        if (!concept->name[0] || !isfinite(concept->activation) ||
            concept->activation < 0.0f || concept->activation > 1.0f)
            continue;

        int already_goal = 0;
        for (int g = 0; g < c->goal_count; ++g) {
            const char* existing = c->goals[g].goal_text;
            if (strncmp(existing, "Investigate ", 12) == 0) existing += 12;
            if (strcmp(existing, concept->name) == 0) {
                already_goal = 1;
                break;
            }
        }
        if (already_goal) continue;

        /* Text and typed-sensor observations use different clocks. A sensor
         * is recent only while its source remains in the current trace. */
        int recent_text = concept->last_observed >= c->cycles - 1 &&
                          concept->last_observed <= c->cycles;
        int recent_sensor = concept->last_observed > c->cycles &&
                            c->last_observation[0] != '\0' &&
                            strstr(c->last_observation, concept->name) != NULL;
        if (!recent_text && !recent_sensor) continue;

        int relation_evidence = 0;
        for (int r = 0; r < c->relation_count && r < MAX_RELATIONS; ++r) {
            if (strcmp(c->relations[r].from, concept->name) == 0 ||
                strcmp(c->relations[r].to, concept->name) == 0) {
                relation_evidence = 1;
                break;
            }
        }
        float curiosity = isfinite(c->curiosity_level)
            ? fmaxf(0.0f, fminf(1.0f, c->curiosity_level)) : 0.0f;
        /* The score makes its ingredients explicit: activation (45%),
         * curiosity (30%), freshness (15%), and relational grounding (10%). */
        float score = 0.45f * concept->activation + 0.30f * curiosity +
                      0.15f + (relation_evidence ? 0.10f : 0.0f);
        if (result->selected_index < 0 ||
            score > result->selected_score + 1e-6f) {
            result->runner_up_index = result->selected_index;
            result->runner_up_score = result->selected_score;
            result->selected_index = i;
            result->selected_score = score;
        } else if (result->runner_up_index < 0 ||
                   score > result->runner_up_score + 1e-6f) {
            result->runner_up_index = i;
            result->runner_up_score = score;
        }
        result->candidate_count++;
    }

    if (result->selected_index < 0) return 0;
    result->confidence_margin = result->runner_up_index < 0
        ? result->selected_score
        : result->selected_score - result->runner_up_score;
    if (result->selected_score < 0.35f) {
        result->reason = COG_AGENCY_DELIBERATION_LOW_CONFIDENCE;
        result->selected_index = -1;
        return 0;
    }
    result->reason = COG_AGENCY_DELIBERATION_SELECTED;
    return 0;
}

void cognition_goal(Cognition* c) {
    if (!c || c->goal_count < 0 || c->goal_count > MAX_PLANS) return;

    CognAgencyDeliberation deliberation;
    if (cognition_agency_deliberate(c, &deliberation) != 0) return;
    int candidate = deliberation.selected_index;

    if (candidate >= 0 && c->goal_count < MAX_PLANS) {
        char proposed[64];
        if (safe_snprintf(proposed, sizeof(proposed), "Investigate %.48s",
                          c->concepts[candidate].name) >= 0) {
            int duplicate = 0;
            for (int i = 0; i < c->goal_count; ++i) {
                if (strcmp(c->goals[i].goal_text, proposed) == 0) {
                    duplicate = 1;
                    break;
                }
            }
            if (!duplicate) {
                CognGoal* goal = &c->goals[c->goal_count++];
                memset(goal, 0, sizeof(*goal));
                safe_strcpy(goal->goal_text, proposed, sizeof(goal->goal_text));
                goal->priority = fmaxf(0.0f, fminf(1.0f,
                                                   deliberation.selected_score));
                goal->created = c->cycles;
                goal->active = 0;
                goal->status = 0;
                if (!c->agency_paused) {
                    c->agency_budget = c->agency_budget <= 60 ? c->agency_budget + 4 : 64;
                    c->agency_enabled = 1;
                }
            }
        }
    }

    /* Deliberation is deterministic: retain one active objective and
     * promote the highest-priority proposal only when no goal is active.
     * Ties preserve insertion order, making decisions reproducible. */
    int active = 0;
    for (int i = 0; i < c->goal_count; ++i)
        if (c->goals[i].active) ++active;
    if (active == 0) {
        int best = -1;
        for (int i = 0; i < c->goal_count; ++i) {
            if (c->goals[i].status != 0) continue;
            if (best < 0 || c->goals[i].priority > c->goals[best].priority)
                best = i;
        }
        if (best >= 0) {
            c->goals[best].active = 1;
            c->goals[best].status = 1;
        }
    }
}

void cognition_plan(Cognition* c) {
    if (!c || c->plan_count < 0 || c->plan_count >= MAX_PLANS || c->goal_count <= 0) return;

    int active = -1;
    for (int i = 0; i < c->goal_count; ++i) {
        if (c->goals[i].active) {
            active = i;
            break;
        }
    }
    if (active < 0) return;

    if (active < c->plan_count) return;
    /* Preserve stable goal/plan indices when pending proposals are rejected
     * before receiving plans. Skipped slots are terminal placeholders. */
    while (c->plan_count < active && c->plan_count < MAX_PLANS) {
        CognPlan* skipped = &c->plans[c->plan_count++];
        memset(skipped, 0, sizeof(*skipped));
        skipped->created = c->cycles;
        skipped->status = 4;
    }
    if (c->plan_count >= MAX_PLANS) return;
    CognPlan* plan = &c->plans[c->plan_count];
    memset(plan, 0, sizeof(*plan));
    const char* subject = c->goals[active].goal_text;
    if (strncmp(subject, "Investigate ", 12) == 0) subject += 12;
    plan->step_count = 2;
    safe_snprintf(plan->steps[0].step_text,
                  sizeof(plan->steps[0].step_text), "Gather evidence: %.24s", subject);
    plan->steps[0].value = c->goals[active].priority;
    safe_snprintf(plan->steps[1].step_text,
                  sizeof(plan->steps[1].step_text), "Evaluate evidence: %.23s", subject);
    plan->steps[1].value = c->goals[active].priority;
    plan->expected_value = c->goals[active].priority;
    plan->created = c->cycles;
    plan->current_step = 0;
    plan->status = 1;
    c->plan_count++;
}

void cognition_act(Cognition* c) {
    if (!c) return;

    /* Create a prediction only when its antecedent is present. It remains
     * pending until an evaluator records an explicit outcome. */
    if (!c->prediction_pending && c->last_observation[0]) {
        int best = -1;
        float best_strength = -1.0f;
        for (int i = 0; i < c->relation_count; ++i) {
            const Relation* relation = &c->relations[i];
            if (strcmp(relation->type, "causal") != 0 ||
                !isfinite(relation->strength) ||
                relation->strength + 1e-6f < COGNITION_PREDICTION_FLOOR ||
                !strstr(c->last_observation, relation->from)) continue;
            if (relation->strength > best_strength) {
                best = i;
                best_strength = relation->strength;
            }
        }
        if (best >= 0) {
            safe_snprintf(c->last_prediction, sizeof(c->last_prediction),
                          "If %s then %s", c->relations[best].from,
                          c->relations[best].to);
            c->prediction_pending = true;
            /* Milestone D: observe the prediction so its outcome can
             * be scored, and remember which relation it came from.
             * The floor above (COGNITION_PREDICTION_FLOOR) is the DQ3
             * eligibility rule: a relation driven below 0.1 stops
             * predicting until a scored outcome lifts it back. */
            cognition_pending_prediction_id = cognition_next_prediction_id++;
            if (cognition_next_prediction_id <= 0) cognition_next_prediction_id = 1;
            safe_strcpy(cognition_pending_from, c->relations[best].from,
                        sizeof(cognition_pending_from));
            safe_strcpy(cognition_pending_to, c->relations[best].to,
                        sizeof(cognition_pending_to));
            metacognition_observe_prediction(cognition_pending_prediction_id,
                                             c->relations[best].strength,
                                             "cognition");
        }
    }

    WorkingMemory* wm = working_memory_module_state();
    if (wm && wm->chunk_count > 3 && c->goal_count > 0) {
        const char* focused = wm_get_most_active(wm);
        if (focused) attention_top_down(attention_module_state(), focused, 0.2f);
    }
}

/* Milestone C (design §7.2/§7.3): pending knowledge queries, drained
 * by the even-cycle reason step. A query queued from the ask: REPL
 * command (from_ask=1) has its answer printed when the consult runs.
 * The queue is process-lifetime; a drained query is not retried. */
#define COGNITION_MAX_PENDING_QUERIES 16

typedef struct {
    char subject[64];
    char predicate[32];
    char object[64];
    int from_ask;
} PendingKnowledgeQuery;

static PendingKnowledgeQuery pending_queries[COGNITION_MAX_PENDING_QUERIES];
static int pending_query_count = 0;

static int cognition_enqueue_knowledge_query(const char* subject,
                                             const char* predicate,
                                             const char* object,
                                             int from_ask) {
    if (!subject || !predicate || !object ||
        subject[0] == '\0' || predicate[0] == '\0' || object[0] == '\0' ||
        strlen(subject) >= 64 || strlen(predicate) >= 32 ||
        strlen(object) >= 64 || pending_query_count < 0 ||
        pending_query_count >= COGNITION_MAX_PENDING_QUERIES) return -1;
    PendingKnowledgeQuery* q = &pending_queries[pending_query_count];
    safe_strcpy(q->subject, subject, sizeof(q->subject));
    safe_strcpy(q->predicate, predicate, sizeof(q->predicate));
    safe_strcpy(q->object, object, sizeof(q->object));
    q->from_ask = from_ask ? 1 : 0;
    pending_query_count++;
    return 0;
}

int cognition_queue_knowledge_query(const char* subject, const char* predicate,
                                    const char* object) {
    return cognition_enqueue_knowledge_query(subject, predicate, object, 0);
}

int cognition_queue_knowledge_query_for_ask(const char* subject,
                                            const char* predicate,
                                            const char* object) {
    return cognition_enqueue_knowledge_query(subject, predicate, object, 1);
}

void cognition_import_reasoning_conclusion(const char* claim, float certainty,
                                          int supporting, int contradicting) {
    Cognition* c = cognition_module_state();
    if (!c || !claim || claim[0] == '\0' || !isfinite(certainty) ||
        supporting < 0 || contradicting < 0) return;
    if (certainty < 0.0f) certainty = 0.0f;
    if (certainty > 1.0f) certainty = 1.0f;
    /* A re-imported claim updates the existing hypothesis in place
     * instead of duplicating it. */
    for (int i = 0; i < c->hypo_count; i++) {
        if (strcmp(c->hypotheses[i].hypothesis, claim) == 0) {
            c->hypotheses[i].confidence = certainty;
            c->hypotheses[i].supporting = supporting;
            c->hypotheses[i].contradicting = contradicting;
            return;
        }
    }
    if (c->hypo_count < 0 || c->hypo_count >= MAX_HYPOS) return;
    safe_strcpy(c->hypotheses[c->hypo_count].hypothesis, claim,
                sizeof(c->hypotheses[c->hypo_count].hypothesis));
    c->hypotheses[c->hypo_count].confidence = certainty;
    c->hypotheses[c->hypo_count].supporting = supporting;
    c->hypotheses[c->hypo_count].contradicting = contradicting;
    c->hypotheses[c->hypo_count].created = c->cycles;
    c->hypotheses[c->hypo_count].tested = 0;
    c->hypo_count++;
}

static long chain_consult_attempts = 0;
static long chain_consult_found = 0;
static long chain_consult_abstained = 0;
long cognition_chain_consult_attempts(void) { return chain_consult_attempts; }
long cognition_chain_consult_found(void) { return chain_consult_found; }
long cognition_chain_consult_abstained(void) { return chain_consult_abstained; }


static long deliberation_allocated = 0;
static long deliberation_spent = 0;
static long deliberation_zero_abstained = 0;
long cognition_deliberation_allocated(void) { return deliberation_allocated; }
long cognition_deliberation_spent(void) { return deliberation_spent; }
long cognition_deliberation_zero_abstained(void) {
    return deliberation_zero_abstained;
}
/* Per-drain deliberation budget in hop units. The queue holds at
 * most 16 queries wanting up to 8 hops each (128); 64 forces a real
 * allocation tradeoff instead of unbounded search per query. */
#define COGNITION_DELIBERATION_BUDGET 64

/* Causal sample registry: bounded, process-lifetime. Variables are
 * registered by name on first record; a record must name exactly the
 * registered set in order once registration exists, so masks stay
 * unambiguous. Observation and intervention stay distinct. */
static CausalData causal_data;
static int causal_data_ready = 0;
static long causal_queries = 0;
static long causal_proposed = 0;
static long causal_abstained = 0;
long cognition_causal_queries(void) { return causal_queries; }
long cognition_causal_proposed(void) { return causal_proposed; }
long cognition_causal_abstained(void) { return causal_abstained; }

int cognition_causal_record(const char* const* names, int name_count,
                            unsigned mask, int intervened_index) {
    if (!names || name_count < 2 || name_count > CAUSAL_MAX_VARS)
        return -1;
    for (int i = 0; i < name_count; i++)
        if (!names[i] || names[i][0] == '\0' ||
            strlen(names[i]) >= CAUSAL_NAME_MAX) return -1;
    if (intervened_index < -1 || intervened_index >= name_count)
        return -1;
    if (!causal_data_ready) {
        causal_data_init(&causal_data);
        for (int i = 0; i < name_count; i++) {
            size_t id = 0;
            if (causal_add_variable(&causal_data, names[i], &id) != CAUSAL_OK ||
                id != (size_t)i) return -1;
        }
        causal_data_ready = 1;
    } else {
        if ((int)causal_data.var_count != name_count) return -1;
        for (int i = 0; i < name_count; i++)
            if (strcmp(causal_data.vars[i].name, names[i]) != 0) return -1;
    }
    if (intervened_index < 0)
        return causal_record(&causal_data, mask, CAUSAL_REGIME_OBSERVE,
                             CAUSAL_NO_TARGET) == CAUSAL_OK ? 0 : -1;
    return causal_record(&causal_data, mask, CAUSAL_REGIME_INTERVENE,
                         (uint8_t)intervened_index) == CAUSAL_OK ? 0 : -1;
}

int cognition_causal_query(const char* cause, const char* effect,
                           CognitionCausalAnswer* out) {
    if (!cause || !effect || !out || cause[0] == '\0' ||
        effect[0] == '\0' || strcmp(cause, effect) == 0) return -1;
    memset(out, 0, sizeof(*out));
    out->abstained = 1;
    causal_queries++;
    int ci = -1, ei = -1;
    if (causal_data_ready) {
        for (size_t i = 0; i < causal_data.var_count; i++) {
            if (strcmp(causal_data.vars[i].name, cause) == 0) ci = (int)i;
            if (strcmp(causal_data.vars[i].name, effect) == 0) ei = (int)i;
        }
    }
    if (ci < 0 || ei < 0 || causal_data.sample_count == 0) {
        causal_abstained++;
        return 0; /* honest abstention: no recorded evidence */
    }
    CausalConfig cfg = {200, 4, 2, 4};
    CausalEdge edges[CAUSAL_MAX_EDGES];
    CausalReport report;
    memset(&report, 0, sizeof(report));
    if (causal_discover(&causal_data, &cfg, edges, CAUSAL_MAX_EDGES,
                        &report) != CAUSAL_OK) {
        causal_abstained++;
        return 0;
    }
    for (size_t i = 0; i < report.edges_proposed; i++) {
        int fwd = edges[i].from == ci && edges[i].to == ei;
        int und = !edges[i].directed &&
                  ((edges[i].from == ci && edges[i].to == ei) ||
                   (edges[i].from == ei && edges[i].to == ci));
        if (fwd || und) {
            out->proposed = 1;
            out->directed = edges[i].directed && fwd;
            out->abstained = 0;
            out->effect_permille = edges[i].effect_permille;
            out->support = (long)edges[i].support;
            causal_proposed++;
            return 0;
        }
    }
    causal_abstained++;
    return 0;
}

/* Drain the pending-query queue through reasoning_consult_query. A
 * verified conclusion is imported into cognition with the conclusion's
 * certainty and the reasoning hypothesis's support/contradiction
 * counts; an ask: query also has its answer printed. When the direct
 * consult does not verify, the multi-hop chain consult runs as
 * additional evidence (ACCEPTED-only, transitive predicates only;
 * it abstains otherwise). A verified chain conclusion is imported
 * the same way and its provenance printed; an abstention changes
 * nothing and the answer stays not verified. Nothing is promoted. */
static void cognition_drain_knowledge_queries(Cognition* c) {
    (void)c;
    if (pending_query_count <= 0) return;
    ReasoningState* r = reasoning_module_state();
    if (!r) return; /* keep the queue; retry at the next reason step */

    int count = pending_query_count;
    pending_query_count = 0; /* drained; new queries wait for the next step */
    /* Pass 1: direct consults. Pass 2 deliberates: unverified queries
     * share one bounded hop budget allocated by test-time compute
     * (ask: queries first), so chain search is a measured tradeoff,
     * not unbounded per query. Zero allocation is a counted
     * abstention; nothing is promoted either way. */
    ReasoningAnswer answers[COGNITION_MAX_PENDING_QUERIES];
    int consult_failed[COGNITION_MAX_PENDING_QUERIES];
    int alloc_hops[COGNITION_MAX_PENDING_QUERIES];
    TtcQuery ttc_queries[COGNITION_MAX_PENDING_QUERIES];
    int ttc_index[COGNITION_MAX_PENDING_QUERIES];
    int ttc_count = 0;
    for (int qi = 0; qi < count; ++qi) {
        PendingKnowledgeQuery* q = &pending_queries[qi];
        alloc_hops[qi] = 0;
        consult_failed[qi] = reasoning_consult_query(
            r, q->subject, q->predicate, q->object, &answers[qi]) != 0;
        if (!consult_failed[qi] && !answers[qi].verified) {
            TtcQuery* tq = &ttc_queries[ttc_count];
            memset(tq, 0, sizeof(*tq));
            safe_strcpy(tq->subject, q->subject, sizeof(tq->subject));
            safe_strcpy(tq->predicate, q->predicate, sizeof(tq->predicate));
            safe_strcpy(tq->object, q->object, sizeof(tq->object));
            tq->priority = q->from_ask ? 100 : 50;
            tq->min_hops = 1;
            tq->want_hops = REASONING_CHAIN_MAX_HOPS;
            ttc_index[ttc_count++] = qi;
        }
    }
    if (ttc_count > 0) {
        int alloc[COGNITION_MAX_PENDING_QUERIES];
        if (ttc_allocate(ttc_queries, ttc_count,
                         COGNITION_DELIBERATION_BUDGET, alloc) == 0) {
            for (int ti = 0; ti < ttc_count; ++ti) {
                alloc_hops[ttc_index[ti]] = alloc[ti];
                deliberation_allocated += alloc[ti];
            }
        }
        /* Allocation failure: every unverified query abstains below,
         * counted; no unbounded fallback search. */
    }
    for (int qi = 0; qi < count; ++qi) {
        PendingKnowledgeQuery* q = &pending_queries[qi];
        ReasoningAnswer answer = answers[qi];
        if (consult_failed[qi]) {
            if (q->from_ask)
                printf("[AGI] ask: %s %s %s -> could not be answered "
                       "(consult failed)\n",
                       q->subject, q->predicate, q->object);
            continue;
        }
        ReasoningChainAnswer chain;
        int chain_ran = 0;
        memset(&chain, 0, sizeof(chain));
        chain.conclusion_index = -1;
        if (!answer.verified) {
            chain_consult_attempts++;
            if (alloc_hops[qi] <= 0) {
                chain.abstained = 1;
                chain_ran = 1;
                chain_consult_abstained++;
                deliberation_zero_abstained++;
            } else if (reasoning_consult_chain(r, q->subject, q->predicate,
                                               q->object, alloc_hops[qi],
                                               &chain) == 0) {
                chain_ran = 1;
                deliberation_spent += chain.found ? chain.hop_count
                                                  : alloc_hops[qi];
                if (chain.found) chain_consult_found++;
                else chain_consult_abstained++;
            }
        }
        /* Causal query: a causes claim that did not verify is put to
         * causal discovery over recorded samples. A discovered edge
         * is PROPOSED only -- printed as such, never imported as a
         * verified conclusion; no edge is a counted abstention. */
        CognitionCausalAnswer causal_answer;
        int causal_ran = 0;
        memset(&causal_answer, 0, sizeof(causal_answer));
        if (!answer.verified && !(chain_ran && chain.verified) &&
            strcmp(q->predicate, "causes") == 0 &&
            cognition_causal_query(q->subject, q->object,
                                   &causal_answer) == 0)
            causal_ran = 1;
        /* Semantic TX reasoning -> planning: publish the consult
         * outcome (direct or chain-verified). Planning counts a
         * verified conclusion and creates a learning plan for an
         * unverified subject gap. Publish refusal (nodes not
         * joined in an isolated harness) is counted there and
         * changes nothing here; nothing is promoted. */
        {
            int verified = answer.verified ||
                           (chain_ran && chain.verified);
            const uint64_t* premises = answer.premise_ids;
            uint32_t premise_count =
                answer.premise_count > 0
                    ? (uint32_t)answer.premise_count
                    : 0;
            if (!answer.verified && chain_ran && chain.verified) {
                premises = chain.premise_ids;
                premise_count = chain.hop_count > 0
                                    ? (uint32_t)chain.hop_count
                                    : 0;
            }
            (void)semantic_tx_conclusion_publish(
                q->subject, q->predicate, q->object, verified,
                answer.support, answer.contradiction, premises,
                premise_count);
        }
        if (chain_ran && chain.verified && chain.conclusion_index >= 0 &&
            chain.conclusion_index < r->adv_conclusion_count) {
            char claim[64];
            safe_snprintf(claim, sizeof(claim), "%s %s %s",
                          q->subject, q->predicate, q->object);
            cognition_import_reasoning_conclusion(
                claim,
                r->adv_conclusions[chain.conclusion_index].certainty,
                chain.hop_count, 0);
        }
        if (answer.verified && answer.conclusion_index >= 0 &&
            answer.conclusion_index < r->adv_conclusion_count) {
            char claim[64];
            safe_snprintf(claim, sizeof(claim), "%s %s %s",
                          q->subject, q->predicate, q->object);
            int supporting = 0, contradicting = 0;
            for (int hi = 0; hi < r->hypothesis_count; ++hi) {
                if (strcmp(r->hypotheses[hi].claim, claim) == 0) {
                    supporting = r->hypotheses[hi].support_count;
                    contradicting = r->hypotheses[hi].contradiction_count;
                    break;
                }
            }
            float certainty =
                r->adv_conclusions[answer.conclusion_index].certainty;
            cognition_import_reasoning_conclusion(claim, certainty,
                                                  supporting, contradicting);
        }
        if (!q->from_ask) continue;
        if (answer.verified && answer.conclusion_index >= 0 &&
            answer.conclusion_index < r->adv_conclusion_count) {
            printf("[AGI] ask: %s %s %s -> verified: %s (certainty %.0f%%)\n",
                   q->subject, q->predicate, q->object,
                   r->adv_conclusions[answer.conclusion_index].statement,
                   r->adv_conclusions[answer.conclusion_index].certainty * 100.0f);
        } else if (chain_ran && chain.verified &&
                   chain.conclusion_index >= 0 &&
                   chain.conclusion_index < r->adv_conclusion_count) {
            printf("[AGI] ask: %s %s %s -> verified via %d-hop chain: %s "
                   "(certainty %.0f%%)\n",
                   q->subject, q->predicate, q->object, chain.hop_count,
                   r->adv_conclusions[chain.conclusion_index].statement,
                   r->adv_conclusions[chain.conclusion_index].certainty *
                       100.0f);
            printf("[AGI]   chain:");
            for (int ni = 0; ni <= chain.hop_count; ++ni)
                printf(" %s%s", chain.nodes[ni],
                       ni < chain.hop_count ? " ->" : "");
            printf("\n");
        } else {
            printf("[AGI] ask: %s %s %s -> not verified%s\n",
                   q->subject, q->predicate, q->object,
                   chain_ran && chain.abstained
                       ? " (chain consult abstained)" : "");
        }
        if (causal_ran && causal_answer.proposed)
            printf("[AGI]   causal: PROPOSED %s causes %s "
                   "(effect %d permille, support %ld; not verified)\n",
                   q->subject, q->object, causal_answer.effect_permille,
                   causal_answer.support);
        else if (causal_ran)
            printf("[AGI]   causal: abstained "
                   "(insufficient recorded evidence)\n");
        if (answer.premise_count == 0 && chain_ran && chain.found) {
            printf("[AGI]   chain premises:");
            for (int pi = 0; pi < chain.hop_count; ++pi)
                printf(" #%llu",
                       (unsigned long long)chain.premise_ids[pi]);
            printf("\n");
        } else if (answer.premise_count > 0) {
            printf("[AGI]   premises:");
            for (int pi = 0; pi < answer.premise_count; ++pi) {
                Assertion premise;
                if (kg_assert_get(answer.premise_ids[pi], &premise) == 0)
                    printf(" #%llu (conf %.2f)",
                           (unsigned long long)answer.premise_ids[pi],
                           (double)premise.confidence);
                else
                    printf(" #%llu",
                           (unsigned long long)answer.premise_ids[pi]);
            }
            printf("\n");
        } else {
            printf("[AGI]   premises: none\n");
        }
    }
}

/* Milestone C (design §10.1, OQ9): sensor promotion. A sensor-derived
 * concept whose activation stays >= 0.8 for 3 consecutive reason steps
 * (i.e. 3 consecutive even cycles) AND has a causal or property
 * relation is proposed as a canonical assertion with status PROPOSED
 * only — never auto-accepted. Confidence is the relation's strength,
 * not the squashed activation (activation is salience, design §6).
 * The assertion is built from typed concept/relation fields only;
 * the last_observation trace string is never parsed (design §10.3).
 *
 * Sensor identification (Milestone B is on main): a concept counts as
 * sensor-derived only if its name is in the sensor-seen set, populated
 * by cognition_perceive_observation from typed observations
 * (cognition_note_sensor_source). Text-derived PERCEPT_EVENT concepts
 * therefore never promote. Concept gains no fields, so the persistence
 * format is unchanged. */
#define COGNITION_PROMOTION_THRESHOLD 0.8f
#define COGNITION_PROMOTION_CYCLES 3
#define COGNITION_MAX_PROMOTION_TRACKED 32

typedef struct {
    char name[32];
    int consecutive;
    long last_cycle;
    int promoted; /* set after one proposal attempt per sustained bout */
} SensorPromotionTrack;

static SensorPromotionTrack promotion_tracks[COGNITION_MAX_PROMOTION_TRACKED];
static int promotion_track_count = 0;

static void cognition_promote_sensor_concepts(Cognition* c) {
    if (!c) return;
    for (int i = 0; i < c->concept_count; ++i) {
        Concept* concept = &c->concepts[i];
        if (concept->type != PERCEPT_EVENT) continue;
        /* Only concepts that arrived via typed observations promote;
         * text-derived PERCEPT_EVENT concepts never do. */
        if (!cognition_is_sensor_source(concept->name)) continue;

        SensorPromotionTrack* track = NULL;
        for (int t = 0; t < promotion_track_count; ++t) {
            if (strcmp(promotion_tracks[t].name, concept->name) == 0) {
                track = &promotion_tracks[t];
                break;
            }
        }
        if (!track) {
            if (promotion_track_count >= COGNITION_MAX_PROMOTION_TRACKED)
                continue;
            track = &promotion_tracks[promotion_track_count++];
            safe_strcpy(track->name, concept->name, sizeof(track->name));
            track->consecutive = 0;
            track->last_cycle = -1;
            track->promoted = 0;
        }

        if (!isfinite(concept->activation) ||
            concept->activation < COGNITION_PROMOTION_THRESHOLD) {
            /* Streak broken: re-arm so a new sustained bout can promote. */
            track->consecutive = 0;
            track->promoted = 0;
            track->last_cycle = c->cycles;
            continue;
        }
        /* Reason steps run on even cycles only, so consecutive even
         * cycles differ by 2. */
        if (track->last_cycle == c->cycles - 2) track->consecutive++;
        else track->consecutive = 1;
        track->last_cycle = c->cycles;
        if (track->consecutive < COGNITION_PROMOTION_CYCLES ||
            track->promoted) continue;

        /* First causal relation about this sensor, else first property
         * relation. Inferred relations are not observations. Note:
         * Relation.from is 24 chars, so a sensor name longer than 23
         * chars can never match its (truncated) relations. */
        const Relation* rel = NULL;
        for (int k = 0; k < c->relation_count && !rel; ++k) {
            if (strcmp(c->relations[k].from, concept->name) == 0 &&
                strcmp(c->relations[k].type, "causal") == 0)
                rel = &c->relations[k];
        }
        if (!rel) {
            for (int k = 0; k < c->relation_count && !rel; ++k) {
                if (strcmp(c->relations[k].from, concept->name) == 0 &&
                    strcmp(c->relations[k].type, "property") == 0)
                    rel = &c->relations[k];
            }
        }
        if (!rel) continue;

        Assertion a;
        memset(&a, 0, sizeof(a));
        safe_strcpy(a.subject, concept->name, sizeof(a.subject));
        safe_strcpy(a.predicate, rel->type, sizeof(a.predicate));
        safe_strcpy(a.object, rel->to, sizeof(a.object));
        a.category = ASSERT_EMPIRICAL;
        a.source_type = SRC_SENSOR;
        safe_strcpy(a.source_id, concept->name, sizeof(a.source_id));
        safe_strcpy(a.method, "sensor-promotion", sizeof(a.method));
        EpisodicMemoryState* em = episodic_memory_module_state();
        const EpisodicMemoryEntry* latest =
            em ? episodic_memory_latest(em) : NULL;
        a.episode_id = latest ? (int64_t)latest->id : -1;
        float confidence = rel->strength;
        if (!isfinite(confidence)) confidence = 0.5f;
        if (confidence < 0.0f) confidence = 0.0f;
        if (confidence > 1.0f) confidence = 1.0f;
        a.confidence = confidence;
        a.status = ASSERT_PROPOSED;
        a.created_at = time(NULL);
        a.updated_at = a.created_at;
        a.supersedes_id = -1;
        a.retracts_id = -1;
        a.premise_count = 0;
        (void)kg_assert_add(&a); /* PROPOSED only; never auto-accept */
        track->promoted = 1;
    }
}

/* Milestone D4 (design §5/§10): learning consolidation. Mirrors the
 * sensor-promotion step above, over the learning store's skills: a
 * skill whose proficiency (grown only by scored successful practice,
 * never bare practice) stays >= 0.8 for 3 consecutive reason steps
 * AND has a causal or property relation is proposed as a canonical
 * assertion, status PROPOSED only — never auto-accepted, and the
 * consolidation step itself promotes nothing. Source is SRC_LEARNING
 * so provenance distinguishes learned proposals from sensor, teach,
 * and inference writes; confidence is the skill's proficiency (the
 * design's "pattern accuracy" for the symbolic learned state that
 * exists — numeric LearningPatterns are unnamed and carry no
 * subject/predicate/object, so they cannot consolidate). One
 * proposal per sustained bout; dropping below threshold re-arms. */
#define COGNITION_CONSOLIDATION_THRESHOLD 0.8f
#define COGNITION_CONSOLIDATION_CYCLES 3
#define COGNITION_MAX_CONSOLIDATION_TRACKED 32

typedef struct {
    char name[24]; /* Skill.name width */
    int consecutive;
    long last_cycle;
    int proposed; /* set after one proposal attempt per sustained bout */
} ConsolidationTrack;

static ConsolidationTrack consolidation_tracks[COGNITION_MAX_CONSOLIDATION_TRACKED];
static int consolidation_track_count = 0;

static void cognition_consolidate_learned_skills(Cognition* c) {
    if (!c) return;
    LearningState* l = learning_module_state();
    if (!l || l->skill_count < 0 || l->skill_count > MAX_SKILLS) return;
    for (int i = 0; i < l->skill_count; ++i) {
        const Skill* skill = &l->skills[i];
        if (!skill->name[0]) continue;

        ConsolidationTrack* track = NULL;
        for (int t = 0; t < consolidation_track_count; ++t) {
            if (strcmp(consolidation_tracks[t].name, skill->name) == 0) {
                track = &consolidation_tracks[t];
                break;
            }
        }
        if (!track) {
            if (consolidation_track_count >=
                COGNITION_MAX_CONSOLIDATION_TRACKED)
                continue;
            track = &consolidation_tracks[consolidation_track_count++];
            safe_strcpy(track->name, skill->name, sizeof(track->name));
            track->consecutive = 0;
            track->last_cycle = -1;
            track->proposed = 0;
        }

        if (!isfinite(skill->proficiency) ||
            skill->proficiency < COGNITION_CONSOLIDATION_THRESHOLD) {
            /* Streak broken: re-arm so a new sustained bout can propose. */
            track->consecutive = 0;
            track->proposed = 0;
            track->last_cycle = c->cycles;
            continue;
        }
        /* Reason steps run on even cycles only, so consecutive even
         * cycles differ by 2. */
        if (track->last_cycle == c->cycles - 2) track->consecutive++;
        else track->consecutive = 1;
        track->last_cycle = c->cycles;
        if (track->consecutive < COGNITION_CONSOLIDATION_CYCLES ||
            track->proposed) continue;

        /* First causal relation about this skill, else first property
         * relation — same selection rule as sensor promotion. */
        const Relation* rel = NULL;
        for (int k = 0; k < c->relation_count && !rel; ++k) {
            if (strcmp(c->relations[k].from, skill->name) == 0 &&
                strcmp(c->relations[k].type, "causal") == 0)
                rel = &c->relations[k];
        }
        if (!rel) {
            for (int k = 0; k < c->relation_count && !rel; ++k) {
                if (strcmp(c->relations[k].from, skill->name) == 0 &&
                    strcmp(c->relations[k].type, "property") == 0)
                    rel = &c->relations[k];
            }
        }
        if (!rel) continue;

        Assertion a;
        memset(&a, 0, sizeof(a));
        safe_strcpy(a.subject, skill->name, sizeof(a.subject));
        safe_strcpy(a.predicate, rel->type, sizeof(a.predicate));
        safe_strcpy(a.object, rel->to, sizeof(a.object));
        a.category = ASSERT_INTERPRETIVE;
        a.source_type = SRC_LEARNING;
        safe_strcpy(a.source_id, skill->name, sizeof(a.source_id));
        safe_strcpy(a.method, "learning-consolidation", sizeof(a.method));
        EpisodicMemoryState* em = episodic_memory_module_state();
        const EpisodicMemoryEntry* latest =
            em ? episodic_memory_latest(em) : NULL;
        a.episode_id = latest ? (int64_t)latest->id : -1;
        float confidence = skill->proficiency;
        if (!isfinite(confidence)) confidence = 0.5f;
        if (confidence < 0.0f) confidence = 0.0f;
        if (confidence > 1.0f) confidence = 1.0f;
        a.confidence = confidence;
        a.status = ASSERT_PROPOSED;
        a.created_at = time(NULL);
        a.updated_at = a.created_at;
        a.supersedes_id = -1;
        a.retracts_id = -1;
        a.premise_count = 0;
        (void)kg_assert_add(&a); /* PROPOSED only; never auto-accept */
        track->proposed = 1;
    }
}

void cognition_run(void* state) {
    Cognition* c = (Cognition*)state;
    if (!c) return;
    if (c->observation_pending) cognition_cycle(c);
    (void)cognition_agency_tick(c);
}

int cognition_agency_enable(Cognition* c, int action_budget) {
    if (!c || action_budget < 1 || action_budget > 64) return -1;
    c->agency_paused = 0;
    c->agency_enabled = 1;
    c->agency_budget = action_budget;
    return 0;
}

void cognition_agency_disable(Cognition* c) {
    if (!c) return;
    c->agency_enabled = 0;
    c->agency_paused = 1;
    c->agency_budget = 0;
}

static int cognition_agency_find_concept(const Cognition* c, const char* name) {
    if (!c || !name) return -1;
    for (int i = 0; i < c->concept_count; ++i)
        if (strcmp(c->concepts[i].name, name) == 0) return i;
    return -1;
}

int cognition_agency_propose_goal(Cognition* c, const char* concept, float priority) {
    if (!c || !concept || !concept[0] ||
        strlen(concept) >= sizeof(c->concepts[0].name) ||
        !isfinite(priority) || priority < 0.0f || priority > 1.0f ||
        c->agency_paused || c->agency_budget < 2 ||
        c->goal_count < 0 || c->goal_count >= MAX_PLANS) return -1;

    for (int i = 0; i < c->goal_count; ++i) {
        const char* existing = c->goals[i].goal_text;
        if (strncmp(existing, "Investigate ", 12) == 0) existing += 12;
        if (strcmp(existing, concept) == 0) return -1;
    }

    int concept_idx = cognition_agency_find_concept(c, concept);
    if (concept_idx < 0) {
        int node_idx = semantic_web_find(concept);
        const web_node* node = node_idx >= 0 ? semantic_web_node(node_idx) : NULL;
        if (!node || (!node->definition[0] && node->edge_count <= 0)) return -1;
        int previous_count = c->concept_count;
        add_concept(c, concept, PERCEPT_OBJECT);
        if (c->concept_count <= previous_count) return -1;
        concept_idx = previous_count;
        /* Graph-derived concepts are not mislabelled as fresh observations. */
        c->concepts[concept_idx].last_observed = -1;
    }

    int goal_idx = c->goal_count++;
    CognGoal* goal = &c->goals[goal_idx];
    memset(goal, 0, sizeof(*goal));
    safe_snprintf(goal->goal_text, sizeof(goal->goal_text),
                  "Investigate %.48s", concept);
    goal->priority = priority;
    goal->created = c->cycles;
    goal->status = 0;
    goal->active = 0;

    int has_active = 0;
    for (int i = 0; i < goal_idx; ++i)
        if (c->goals[i].status == 1 && c->goals[i].active) {
            has_active = 1;
            break;
        }
    if (!has_active) {
        goal->status = 1;
        goal->active = 1;
    }
    c->agency_enabled = 1;
    return goal_idx;
}

int cognition_agency_reprioritize_goal(Cognition* c, int goal_index, float priority) {
    if (!c || goal_index < 0 || goal_index >= c->goal_count ||
        !isfinite(priority) || priority < 0.0f || priority > 1.0f ||
        c->goals[goal_index].status != 0) return -1;
    c->goals[goal_index].priority = priority;
    return 0;
}

int cognition_agency_reject_goal(Cognition* c, int goal_index) {
    if (!c || goal_index < 0 || goal_index >= c->goal_count ||
        c->goals[goal_index].status != 0) return -1;
    c->goals[goal_index].status = 4;
    c->goals[goal_index].active = 0;
    return 0;
}

int cognition_agency_review_goal(const Cognition* c, int goal_index,
                                  CognAgencyGoalReview* review) {
    if (!c || !review || c->concept_count < 0 ||
        c->concept_count > MAX_CONCEPTS || c->relation_count < 0 ||
        c->relation_count > MAX_RELATIONS || c->hypo_count < 0 ||
        c->hypo_count > MAX_HYPOS || c->goal_count < 0 ||
        c->goal_count > MAX_PLANS || goal_index < 0 ||
        goal_index >= c->goal_count || c->goals[goal_index].status != 1 ||
        !c->goals[goal_index].active) return -1;

    memset(review, 0, sizeof(*review));
    review->goal_index = goal_index;
    review->decision = COG_AGENCY_REVIEW_INSUFFICIENT_EVIDENCE;
    const char* subject = c->goals[goal_index].goal_text;
    if (strncmp(subject, "Investigate ", 12) == 0) subject += 12;
    if (!subject[0]) return -1;

    const Concept* concept = NULL;
    for (int i = 0; i < c->concept_count; ++i) {
        if (strcmp(c->concepts[i].name, subject) == 0) {
            concept = &c->concepts[i];
            break;
        }
    }

    float relation_total = 0.0f;
    int relation_count = 0;
    for (int i = 0; i < c->relation_count; ++i) {
        const Relation* relation = &c->relations[i];
        if (strcmp(relation->from, subject) != 0 &&
            strcmp(relation->to, subject) != 0) continue;
        if (isfinite(relation->strength) && relation->strength > 0.0f) {
            relation_total += fminf(1.0f, relation->strength);
            relation_count++;
        }
    }
    for (int i = 0; i < c->hypo_count; ++i) {
        const Hypothesis* hypothesis = &c->hypotheses[i];
        if (!strstr(hypothesis->hypothesis, subject)) continue;
        if (hypothesis->supporting > 0 &&
            review->supporting_evidence <= INT_MAX - hypothesis->supporting)
            review->supporting_evidence += hypothesis->supporting;
        if (hypothesis->contradicting > 0 &&
            review->contradicting_evidence <= INT_MAX - hypothesis->contradicting)
            review->contradicting_evidence += hypothesis->contradicting;
    }

    if (!concept && relation_count == 0 &&
        review->supporting_evidence == 0 &&
        review->contradicting_evidence == 0) return 0;

    float activation = 0.5f;
    if (concept && isfinite(concept->activation))
        activation = fmaxf(0.0f, fminf(1.0f, concept->activation));
    float relation_support = relation_count > 0
        ? relation_total / (float)relation_count : 0.0f;
    float total = (float)review->supporting_evidence +
                   (float)review->contradicting_evidence;
    float hypothesis_balance = total > 0.0f
        ? (float)review->supporting_evidence / total : 0.5f;
    review->evidence_score = 0.50f * activation +
                             0.25f * relation_support +
                             0.25f * hypothesis_balance;
    review->revised_priority = fmaxf(0.0f, fminf(1.0f,
                                                  review->evidence_score));

    if (review->contradicting_evidence >= 2 &&
        review->contradicting_evidence >
            review->supporting_evidence + 1) {
        review->decision = COG_AGENCY_REVIEW_ABANDON;
    } else if (review->contradicting_evidence >
                   review->supporting_evidence ||
               fabsf(review->revised_priority -
                     c->goals[goal_index].priority) >= 0.20f) {
        review->decision = COG_AGENCY_REVIEW_REVISE;
    } else {
        review->decision = COG_AGENCY_REVIEW_CONTINUE;
    }
    return 0;
}

int cognition_agency_apply_goal_review(Cognition* c,
                                       const CognAgencyGoalReview* review) {
    if (!c || !review || review->goal_index < 0 ||
        review->goal_index >= c->goal_count ||
        c->goals[review->goal_index].status != 1 ||
        !c->goals[review->goal_index].active ||
        !isfinite(review->revised_priority) ||
        review->revised_priority < 0.0f ||
        review->revised_priority > 1.0f) return -1;

    CognGoal* goal = &c->goals[review->goal_index];
    if (review->decision == COG_AGENCY_REVIEW_CONTINUE) return 0;
    if (review->decision == COG_AGENCY_REVIEW_REVISE) {
        goal->priority = review->revised_priority;
        return 1;
    }
    if (review->decision != COG_AGENCY_REVIEW_ABANDON) return -1;

    goal->status = 4;
    goal->active = 0;
    if (review->goal_index < c->plan_count &&
        c->plans[review->goal_index].status == 1)
        c->plans[review->goal_index].status = 4;

    int best = -1;
    for (int i = 0; i < c->goal_count; ++i) {
        if (c->goals[i].status != 0) continue;
        if (best < 0 || c->goals[i].priority > c->goals[best].priority)
            best = i;
    }
    if (best >= 0) {
        c->goals[best].status = 1;
        c->goals[best].active = 1;
    }
    return 2;
}

static int cognition_agency_has_goal(const Cognition* c, const char* concept) {
    if (!c || !concept) return 0;
    for (int i = 0; i < c->goal_count; ++i) {
        const char* subject = c->goals[i].goal_text;
        if (strncmp(subject, "Investigate ", 12) == 0) subject += 12;
        if (strcmp(subject, concept) == 0) return 1;
    }
    return 0;
}

static int cognition_agency_has_relation(const Cognition* c, const char* concept) {
    if (!c || !concept) return 0;
    for (int i = 0; i < c->relation_count; ++i)
        if (strcmp(c->relations[i].from, concept) == 0 ||
            strcmp(c->relations[i].to, concept) == 0) return 1;
    return 0;
}

/* When observed goals are exhausted, spend only already-granted action
 * credits to pursue an unexamined endpoint of a known relation. This is a
 * self-generated goal: it is selected from the agent's own knowledge state,
 * not copied from the latest user input. */
static int cognition_agency_propose_internal_goal(Cognition* c) {
    if (!c || c->goal_count < 0 || c->goal_count >= MAX_PLANS ||
        c->agency_budget < 2) return -1;
    int best = -1;
    float best_score = -1.0f;
    for (int i = 0; i < c->concept_count; ++i) {
        const Concept* concept = &c->concepts[i];
        if (!concept->name[0] || cognition_agency_has_goal(c, concept->name) ||
            !cognition_agency_has_relation(c, concept->name) ||
            !isfinite(concept->activation) || concept->activation < 0.0f ||
            concept->activation > 1.0f) continue;
        float score = 0.6f * concept->activation +
                      0.4f * fminf(1.0f, fmaxf(0.0f, c->curiosity_level));
        if (score > best_score) {
            best = i;
            best_score = score;
        }
    }
    if (best < 0) return -1;
    return cognition_agency_propose_goal(
        c, c->concepts[best].name,
        fmaxf(0.0f, fminf(1.0f, best_score)));
}

static void cognition_agency_record_decision(
    Cognition* c, int kind, int reason, int outcome, int goal_index,
    int step_index, int budget_before, float priority,
    const char* action, const char* rationale) {
    if (!c) return;
    if (kind == COG_AGENCY_DECISION_ABSTAIN && c->agency_decision_count > 0) {
        int latest = (c->agency_decision_next + COG_AGENCY_DECISION_HISTORY - 1) %
                     COG_AGENCY_DECISION_HISTORY;
        const CognAgencyDecision* previous = &c->agency_decisions[latest];
        if (previous->kind == kind && previous->reason == reason &&
            previous->goal_index == goal_index &&
            previous->step_index == step_index &&
            previous->budget_after == c->agency_budget &&
            previous->cycle == c->cycles) return;
    }
    int slot = c->agency_decision_next;
    CognAgencyDecision* decision = &c->agency_decisions[slot];
    memset(decision, 0, sizeof(*decision));
    decision->kind = kind;
    decision->reason = reason;
    decision->outcome = outcome;
    decision->goal_index = goal_index;
    decision->step_index = step_index;
    decision->budget_before = budget_before;
    decision->budget_after = c->agency_budget;
    if (c->agency_decision_sequence < (uint64_t)INT64_MAX)
        c->agency_decision_sequence++;
    decision->sequence = c->agency_decision_sequence;
    decision->cycle = c->cycles;
    decision->goal_priority = isfinite(priority) ?
        fmaxf(0.0f, fminf(1.0f, priority)) : 0.0f;
    safe_snprintf(decision->action, sizeof(decision->action), "%s",
                  action && action[0] ? action : "none");
    safe_snprintf(decision->rationale, sizeof(decision->rationale), "%s",
                  rationale ? rationale : "");
    c->agency_decision_next =
        (slot + 1) % COG_AGENCY_DECISION_HISTORY;
    if (c->agency_decision_count < COG_AGENCY_DECISION_HISTORY)
        c->agency_decision_count++;
}

static int cognition_agency_action_pair_allowed(PermissionAction permission,
                                                     const char* action,
                                                     const char* resource) {
    return action && resource &&
        ((permission == PERMISSION_READ &&
          strcmp(action, "agency.inspect_evidence") == 0 &&
          strcmp(resource, "cognition:local-knowledge") == 0) ||
         (permission == PERMISSION_WRITE &&
          strcmp(action, "agency.record_evidence") == 0 &&
          strcmp(resource, "cognition:episodic-memory") == 0) ||
         (permission == PERMISSION_READ &&
          strcmp(action, "agency.evaluate_evidence") == 0 &&
          strcmp(resource, "cognition:local-knowledge") == 0));
}

bool cognition_agency_action_is_allowlisted(PermissionAction permission,
                                        const char* action,
                                        const char* resource) {
    CognAgencyGatewayState* state = &cognition_agency_gateway_state;
    return state->initialized &&
           cognition_agency_action_pair_allowed(permission, action, resource) &&
           permission_manager_check(&state->permissions, permission, resource);
}

uint64_t cognition_agency_denial_count(ActionGatewayDenialReason reason) {
    CognAgencyGatewayState* state = &cognition_agency_gateway_state;
    if (!state->initialized) return 0;
    return action_gateway_denial_count(&state->gateway, reason);
}

ActionGatewayDenialReason cognition_agency_last_denial_reason(void) {
    CognAgencyGatewayState* state = &cognition_agency_gateway_state;
    if (!state->initialized) return ACTION_GATEWAY_DENIAL_NONE;
    return action_gateway_last_denial_reason(&state->gateway);
}

int cognition_agency_report(const Cognition* c, CognAgencyReport* report) {
    if (!c || !report) return -1;
    if (c->goal_count < 0 || c->goal_count > MAX_PLANS ||
        c->plan_count < 0 || c->plan_count > MAX_PLANS ||
        c->agency_decision_count < 0 ||
        c->agency_decision_count > COG_AGENCY_DECISION_HISTORY ||
        c->agency_budget < 0 || c->agency_actions < 0) return -1;
    CognAgencyReport r;
    memset(&r, 0, sizeof(r));
    r.enabled = c->agency_enabled ? 1 : 0;
    r.paused = c->agency_paused ? 1 : 0;
    r.budget = c->agency_budget;
    r.actions = c->agency_actions;
    for (int i = 0; i < c->goal_count; ++i) {
        switch (c->goals[i].status) {
            case 0: r.goals_pending++; break;
            case 1: r.goals_active++; break;
            case 2: r.goals_completed++; break;
            case 3: r.goals_failed++; break;
            case 4: r.goals_rejected++; break;
            default: return -1;
        }
    }
    for (int i = 0; i < c->plan_count; ++i)
        if (c->plans[i].status == 1) r.plans_active++;
    r.decisions_retained = c->agency_decision_count;
    for (int i = 0; i < c->agency_decision_count; ++i) {
        const CognAgencyDecision* d = &c->agency_decisions[i];
        if (d->kind == COG_AGENCY_DECISION_ACT) r.decisions_act++;
        else if (d->kind == COG_AGENCY_DECISION_ABSTAIN) r.decisions_abstain++;
        if (d->outcome == COG_AGENCY_OUTCOME_SUCCEEDED) r.outcomes_succeeded++;
        else if (d->outcome == COG_AGENCY_OUTCOME_FAILED) r.outcomes_failed++;
    }
    r.abstention_rate_milli = r.decisions_retained > 0
        ? (r.decisions_abstain * 1000) / r.decisions_retained : -1;
    r.gateway_executed = c->agency_gateway_executed;
    r.gateway_denied = c->agency_gateway_denied;
    for (int reason = 1; reason < ACTION_GATEWAY_DENIAL_REASON_COUNT; ++reason) {
        uint64_t n = cognition_agency_denial_count(
            (ActionGatewayDenialReason)reason);
        r.denial_total = (UINT64_MAX - r.denial_total < n)
            ? UINT64_MAX : r.denial_total + n;
    }
    r.last_denial_reason = cognition_agency_last_denial_reason();
    *report = r;
    return 0;
}

static bool cognition_agency_execute_action(
    Cognition* c, PermissionAction permission, const char* action,
    const char* resource, ActionGatewayExecuteFn executor, void* context,
    char* result, size_t result_size) {
    if (!c || !executor || !result || result_size == 0) return false;
    CognAgencyGatewayState* state = &cognition_agency_gateway_state;
    if (!cognition_agency_action_is_allowlisted(permission, action, resource)) {
        if (c->agency_gateway_denied < UINT64_MAX) c->agency_gateway_denied++;
        /* Record in the gateway ledger, not just the denied total,
         * so sum(reasons) == denied holds for allowlist refusals. */
        (void)action_gateway_record_denial(
            &state->gateway, ACTION_GATEWAY_DENIAL_ALLOWLIST);
        return false;
    }
    int64_t now = clock_now_ms();
    state->now_ms = now > 0 ? (uint64_t)now : 0;
    /* Designated initializer: ActionGatewayRequest gained
     * require_durable_idempotency after fingerprint (PR 153-155 stack);
     * a positional initializer silently shifted approval_id/rate_cost
     * and denied every action. require_durable_idempotency is false
     * because no IdempotencyStore is wired for these internal actions
     * (see gateway init); approval_id 0 = no approval required for the
     * allowlisted internal pairs; rate_cost must be positive. */
    ActionGatewayRequest request = {
        .permission = permission,
        .requester = "agent:cognition",
        .action = action,
        .resource = resource,
        .idempotency_key = NULL,
        .fingerprint = NULL,
        .require_durable_idempotency = false,
        .approval_id = 0,
        .rate_cost = 1.0
    };
    bool allowed = action_gateway_execute(&state->gateway, &request,
                                          executor, context, result,
                                          result_size);
    if (allowed) {
        if (c->agency_gateway_executed < UINT64_MAX)
            c->agency_gateway_executed++;
    } else if (c->agency_gateway_denied < UINT64_MAX) {
        c->agency_gateway_denied++;
    }
    return allowed;
}

typedef struct {
    Cognition* cognition;
    const char* subject;
    int concept_idx;
    int grounded;
    int succeeded;
    char evidence[256];
} CognAgencyActionContext;

static int cognition_agency_inspect_action(void* context, const char* action,
                                          const char* resource, char* result,
                                          size_t result_size) {
    CognAgencyActionContext* ctx = (CognAgencyActionContext*)context;
    if (!ctx || !ctx->cognition || !ctx->subject ||
        strcmp(action, "agency.inspect_evidence") != 0 ||
        strcmp(resource, "cognition:local-knowledge") != 0) return -1;
    Cognition* c = ctx->cognition;
    int node_idx = semantic_web_find(ctx->subject);
    const web_node* node = node_idx >= 0 ? semantic_web_node(node_idx) : NULL;
    int relation_evidence = cognition_agency_has_relation(c, ctx->subject);
    int graph_evidence = node &&
        (node->definition[0] != '\0' || node->edge_count > 0);
    ctx->grounded = ctx->concept_idx >= 0 &&
        (c->last_observation[0] != '\0' || relation_evidence || graph_evidence);
    if (!ctx->grounded) {
        safe_snprintf(result, result_size, "no-grounded-source");
        return 0;
    }
    safe_snprintf(ctx->evidence, sizeof(ctx->evidence),
                  "Agency evidence for %.40s: observation=%.80s; graph_definition=%s; graph_edges=%d",
                  ctx->subject, c->last_observation,
                  (node && node->definition[0]) ? node->definition : "unavailable",
                  node ? node->edge_count : 0);
    safe_snprintf(result, result_size, "inspected");
    return 0;
}

static int cognition_agency_record_action(void* context, const char* action,
                                          const char* resource, char* result,
                                          size_t result_size) {
    CognAgencyActionContext* ctx = (CognAgencyActionContext*)context;
    if (!ctx || !ctx->cognition || !ctx->subject || !ctx->grounded ||
        strcmp(action, "agency.record_evidence") != 0 ||
        strcmp(resource, "cognition:episodic-memory") != 0) return -1;
    EpisodicMemoryState* em = episodic_memory_module_state();
    if (em) {
        for (int i = 0; i < em->episode_count; ++i) {
            const EpisodicMemoryEntry* entry = &em->episodes[i];
            if (strcmp(entry->source, "cognition") == 0 &&
                strstr(entry->event, "Agency evidence for") != NULL &&
                strstr(entry->event, ctx->subject) != NULL) {
                ctx->succeeded = 1;
                safe_snprintf(result, result_size, "already-recorded");
                return 0;
            }
        }
    }
    int episodes_before = cognition_episodic_count(ctx->cognition);
    cognition_record_episodic(ctx->cognition, ctx->evidence, 0.5f);
    const EpisodicMemoryEntry* recorded =
        episodic_memory_latest(episodic_memory_module_state());
    ctx->succeeded =
        cognition_episodic_count(ctx->cognition) > episodes_before &&
        recorded && strcmp(recorded->source, "cognition") == 0 &&
        strstr(recorded->event, ctx->subject) != NULL;
    safe_snprintf(result, result_size, "%s",
                  ctx->succeeded ? "recorded" : "record-failed");
    return 0;
}

static int cognition_agency_evaluate_action(void* context, const char* action,
                                            const char* resource, char* result,
                                            size_t result_size) {
    CognAgencyActionContext* ctx = (CognAgencyActionContext*)context;
    if (!ctx || !ctx->cognition || !ctx->subject ||
        strcmp(action, "agency.evaluate_evidence") != 0 ||
        strcmp(resource, "cognition:local-knowledge") != 0) return -1;
    Cognition* c = ctx->cognition;
    int relation_evidence = cognition_agency_has_relation(c, ctx->subject);
    int node_idx = semantic_web_find(ctx->subject);
    const web_node* node = node_idx >= 0 ? semantic_web_node(node_idx) : NULL;
    int graph_evidence = node &&
        (node->definition[0] != '\0' || node->edge_count > 0);
    EpisodicMemoryState* em = episodic_memory_module_state();
    int recorded_evidence = 0;
    int sensor_evidence = 0;
    if (em) {
        for (int i = 0; i < em->episode_count; ++i) {
            const EpisodicMemoryEntry* entry = &em->episodes[i];
            if (strcmp(entry->source, "cognition") != 0 ||
                strstr(entry->event, "Agency evidence for") == NULL ||
                strstr(entry->event, ctx->subject) == NULL) continue;
            recorded_evidence = 1;
            if (strstr(entry->event, "observation=sensor:") != NULL)
                sensor_evidence = 1;
        }
    }
    ctx->succeeded = ctx->concept_idx >= 0 && recorded_evidence &&
        (relation_evidence || graph_evidence || sensor_evidence);
    safe_snprintf(result, result_size, "%s",
                  ctx->succeeded ? "grounded" : "insufficient-evidence");
    return 0;
}

int cognition_agency_tick(Cognition* c) {
    if (!c || c->goal_count < 0 || c->goal_count > MAX_PLANS ||
        c->plan_count < 0 || c->plan_count > MAX_PLANS ||
        c->agency_decision_count < 0 ||
        c->agency_decision_count > COG_AGENCY_DECISION_HISTORY ||
        c->agency_decision_next < 0 ||
        c->agency_decision_next >= COG_AGENCY_DECISION_HISTORY) return -1;
    int budget_before = c->agency_budget;
    if (c->agency_paused) {
        cognition_agency_record_decision(c, COG_AGENCY_DECISION_ABSTAIN,
            COG_AGENCY_REASON_PAUSED, COG_AGENCY_OUTCOME_ABSTAINED,
            -1, -1, budget_before, 0.0f, NULL, "Agency is persistently paused.");
        return 0;
    }
    if (c->agency_budget <= 0) {
        c->agency_enabled = 0;
        cognition_agency_record_decision(c, COG_AGENCY_DECISION_ABSTAIN,
            COG_AGENCY_REASON_NO_BUDGET, COG_AGENCY_OUTCOME_ABSTAINED,
            -1, -1, budget_before, 0.0f, NULL, "No action credits remain.");
        return 0;
    }
    if (!c->agency_enabled) {
        cognition_agency_record_decision(c, COG_AGENCY_DECISION_ABSTAIN,
            COG_AGENCY_REASON_DISABLED, COG_AGENCY_OUTCOME_ABSTAINED,
            -1, -1, budget_before, 0.0f, NULL, "Agency is disabled.");
        return 0;
    }
    int goal_idx = -1;
    for (int i = 0; i < c->goal_count; ++i)
        if (c->goals[i].status == 1 && c->goals[i].active) {
            goal_idx = i;
            break;
        }
    if (goal_idx < 0) {
        int best = -1;
        for (int i = 0; i < c->goal_count; ++i) {
            if (c->goals[i].status != 0) continue;
            if (best < 0 || c->goals[i].priority > c->goals[best].priority)
                best = i;
        }
        if (best < 0) best = cognition_agency_propose_internal_goal(c);
        if (best < 0) {
            c->agency_enabled = 0;
            cognition_agency_record_decision(c, COG_AGENCY_DECISION_ABSTAIN,
                COG_AGENCY_REASON_NO_GOAL, COG_AGENCY_OUTCOME_ABSTAINED,
                -1, -1, budget_before, 0.0f, NULL,
                "No justified goal is available in the current knowledge state.");
            return 0;
        }
        if (c->goals[best].status == 0) {
            c->goals[best].status = 1;
            c->goals[best].active = 1;
        }
        goal_idx = best;
    }
    if (goal_idx >= c->plan_count) cognition_plan(c);
    if (goal_idx >= c->plan_count) {
        c->agency_enabled = 0;
        cognition_agency_record_decision(c, COG_AGENCY_DECISION_ABSTAIN,
            COG_AGENCY_REASON_INVALID_PLAN, COG_AGENCY_OUTCOME_ABSTAINED,
            goal_idx, -1, budget_before, c->goals[goal_idx].priority, NULL,
            "The selected goal has no stable plan slot.");
        return 0;
    }
    CognPlan* plan = &c->plans[goal_idx];
    if (plan->status != 1 || plan->current_step < 0 ||
        plan->current_step >= plan->step_count) {
        c->agency_enabled = 0;
        cognition_agency_record_decision(c, COG_AGENCY_DECISION_ABSTAIN,
            COG_AGENCY_REASON_INVALID_PLAN, COG_AGENCY_OUTCOME_ABSTAINED,
            goal_idx, plan->current_step, budget_before,
            c->goals[goal_idx].priority, NULL,
            "The active plan has no executable step.");
        return 0;
    }
    if (c->agency_budget < plan->step_count - plan->current_step) {
        c->agency_enabled = 0;
        cognition_agency_record_decision(c, COG_AGENCY_DECISION_ABSTAIN,
            COG_AGENCY_REASON_INSUFFICIENT_BUDGET, COG_AGENCY_OUTCOME_ABSTAINED,
            goal_idx, plan->current_step, budget_before,
            c->goals[goal_idx].priority, plan->steps[plan->current_step].step_text,
            "Insufficient budget to finish the remaining plan.");
        return 0;
    }

    const char* subject = c->goals[goal_idx].goal_text;
    if (strncmp(subject, "Investigate ", 12) == 0) subject += 12;
    int concept_idx = cognition_agency_find_concept(c, subject);
    int succeeded = 0;
    CognAgencyActionContext action_context = {
        c, subject, concept_idx, 0, 0, {0}
    };
    char action_result[ACTION_GATEWAY_RESULT] = {0};
    bool allowed = false;
    if (plan->current_step == 0) {
        allowed = cognition_agency_execute_action(
            c, PERMISSION_READ, "agency.inspect_evidence",
            "cognition:local-knowledge", cognition_agency_inspect_action,
            &action_context, action_result, sizeof(action_result));
        if (!allowed) {
            c->agency_enabled = 0;
            cognition_agency_record_decision(c, COG_AGENCY_DECISION_ABSTAIN,
                COG_AGENCY_REASON_POLICY_DENIED, COG_AGENCY_OUTCOME_ABSTAINED,
                goal_idx, plan->current_step, budget_before,
                c->goals[goal_idx].priority, "agency.inspect_evidence",
                "The action gateway denied local knowledge inspection.");
            return 0;
        }
        if (action_context.grounded) {
            allowed = cognition_agency_execute_action(
                c, PERMISSION_WRITE, "agency.record_evidence",
                "cognition:episodic-memory", cognition_agency_record_action,
                &action_context, action_result, sizeof(action_result));
            if (!allowed) {
                c->agency_enabled = 0;
                cognition_agency_record_decision(c, COG_AGENCY_DECISION_ABSTAIN,
                    COG_AGENCY_REASON_POLICY_DENIED, COG_AGENCY_OUTCOME_ABSTAINED,
                    goal_idx, plan->current_step, budget_before,
                    c->goals[goal_idx].priority, "agency.record_evidence",
                    "The action gateway denied the episodic-memory write.");
                return 0;
            }
        }
        succeeded = action_context.succeeded;
    } else if (plan->current_step == 1) {
        allowed = cognition_agency_execute_action(
            c, PERMISSION_READ, "agency.evaluate_evidence",
            "cognition:local-knowledge", cognition_agency_evaluate_action,
            &action_context, action_result, sizeof(action_result));
        if (!allowed) {
            c->agency_enabled = 0;
            cognition_agency_record_decision(c, COG_AGENCY_DECISION_ABSTAIN,
                COG_AGENCY_REASON_POLICY_DENIED, COG_AGENCY_OUTCOME_ABSTAINED,
                goal_idx, plan->current_step, budget_before,
                c->goals[goal_idx].priority, "agency.evaluate_evidence",
                "The action gateway denied local evidence evaluation.");
            return 0;
        }
        succeeded = action_context.succeeded;
    } else {
        c->agency_enabled = 0;
        cognition_agency_record_decision(c, COG_AGENCY_DECISION_ABSTAIN,
            COG_AGENCY_REASON_INVALID_PLAN, COG_AGENCY_OUTCOME_ABSTAINED,
            goal_idx, plan->current_step, budget_before,
            c->goals[goal_idx].priority, NULL,
            "The plan step has no registered internal action.");
        return 0;
    }
    c->agency_budget--;
    if (c->agency_actions < INT_MAX) c->agency_actions++;
    if (!succeeded) {
        plan->status = 3;
        c->goals[goal_idx].status = 3;
        c->goals[goal_idx].active = 0;
    } else {
        plan->current_step++;
        if (plan->current_step >= plan->step_count) {
            plan->status = 2;
            c->goals[goal_idx].status = 2;
            c->goals[goal_idx].active = 0;
        }
    }
    if (c->agency_budget <= 0) c->agency_enabled = 0;
    cognition_agency_record_decision(c, COG_AGENCY_DECISION_ACT,
        succeeded ? COG_AGENCY_REASON_GOAL_STEP : COG_AGENCY_REASON_EVIDENCE_FAILED,
        succeeded ? COG_AGENCY_OUTCOME_SUCCEEDED : COG_AGENCY_OUTCOME_FAILED,
        goal_idx, plan->current_step - (succeeded ? 1 : 0), budget_before,
        c->goals[goal_idx].priority,
        plan->steps[(succeeded && plan->current_step > 0) ? plan->current_step - 1 : 0].step_text,
        succeeded ? "Read-only evidence action completed and was verified."
                  : "Evidence did not satisfy the goal's completion criteria.");
    return 1;
}

void cognition_cycle(Cognition* c) {
    if (!c) return;
    clock_t t_start, t_end;
    bool has_observation = c->observation_pending;
    c->observation_pending = false;
    if (c->cycles < INT_MAX) ++c->cycles;

    t_start = clock();
    cognition_learn(c);
    t_end = clock();
    c->profile_learn_us = (long)((t_end - t_start) * 1000000 / CLOCKS_PER_SEC);

    t_start = clock();
    cognition_update_working_memory(c);
    t_end = clock();
    c->profile_wm_us = (long)((t_end - t_start) * 1000000 / CLOCKS_PER_SEC);

    t_start = clock();
    if (has_observation) {
        cognition_record_episodic(c, c->last_observation, 0.3f);
        memory_run(memory_module_state());
    }
    t_end = clock();
    c->profile_episodic_us = (long)((t_end - t_start) * 1000000 / CLOCKS_PER_SEC);

    t_start = clock();
    cognition_drive_curiosity(c);
    t_end = clock();
    c->profile_curiosity_us = (long)((t_end - t_start) * 1000000 / CLOCKS_PER_SEC);

    t_start = clock();
    if (c->cycles % 2 == 0) {
        cognition_reason(c);
        cognition_generate_counterfactuals(c);
        /* Milestone C: consult the reasoning module for queued
         * knowledge queries, then propose assertions for sensors
         * with sustained high activation. cognition_reason above
         * is unchanged (private transitive closure). */
        cognition_drain_knowledge_queries(c);
        cognition_promote_sensor_concepts(c);
        cognition_consolidate_learned_skills(c);
    }
    t_end = clock();
    c->profile_reason_us += (long)((t_end - t_start) * 1000000 / CLOCKS_PER_SEC);
    if (c->cycles % 2 != 0) c->profile_reason_us = 0;

    t_start = clock();
    cognition_goal(c);
    t_end = clock();
    c->profile_goal_us = (long)((t_end - t_start) * 1000000 / CLOCKS_PER_SEC);

    t_start = clock();
    cognition_plan(c);
    t_end = clock();
    c->profile_plan_us = (long)((t_end - t_start) * 1000000 / CLOCKS_PER_SEC);

    t_start = clock();
    cognition_act(c);
    t_end = clock();
    c->profile_act_us = (long)((t_end - t_start) * 1000000 / CLOCKS_PER_SEC);

    /* Milestone D (D2): run the learning store's skill-forgetting
     * pass once per 10 cycles. learning_run decays only unpracticed
     * skills (0.01 per tick, floored at 0.1); it never touches
     * experiences or rewards. learning_run works on the bare
     * learning state (no system context needed). */
    if (c->cycles % 10 == 0) {
        learning_run(learning_module_state());
    }

    c->profile_total_us = c->profile_perceive_us + c->profile_learn_us + c->profile_wm_us +
                          c->profile_episodic_us + c->profile_curiosity_us + c->profile_reason_us +
                          c->profile_goal_us + c->profile_plan_us + c->profile_act_us;

}

float cognition_get_appreciation(Cognition* c) {
    return c ? c->appreciation : 0.0f;
}

void cognition_handle_user_feedback(Cognition* c, const char* input) {
    if (!c || !input || strncmp(input, "feedback:", 9) != 0) return;
    const char* rating = input + 9;
    while (*rating == ' ' || *rating == '\t') ++rating;
    if (strcmp(rating, "good") == 0) {
        c->appreciation = fminf(1.0f, c->appreciation + 0.1f);
    } else if (strcmp(rating, "bad") == 0) {
        c->appreciation = fmaxf(0.0f, c->appreciation - 0.1f);
    }
}

const char* cognition_appreciation_message(Cognition* c) {
    if (!c) return "No feedback recorded";
    if (c->appreciation > 0.8f) return "I am performing excellently!";
    if (c->appreciation > 0.6f) return "I am doing well.";
    if (c->appreciation > 0.4f) return "I am learning.";
    if (c->appreciation > 0.2f) return "I am trying to understand.";
    return "I need more input to learn.";
}

const char* cognition_get_goal(Cognition* c) {
    if (!c) return "No active goal";
    for (int i = 0; i < c->goal_count; i++) {
        if (c->goals[i].active) return c->goals[i].goal_text;
    }
    return "No active goal";
}

const char* cognition_get_prediction(Cognition* c) {
    if (!c) return "No prediction yet";
    return c->last_prediction[0] ? c->last_prediction : "No prediction yet";
}

void cognition_record_prediction_outcome(Cognition* c, const char* prediction,
                                         bool occurred) {
    if (!c || !prediction || !c->prediction_pending ||
        strcmp(c->last_prediction, prediction) != 0 ||
        c->predictions_scored == INT_MAX) return;
    ++c->predictions_scored;
    if (occurred && c->predictions_correct < INT_MAX) ++c->predictions_correct;
    c->prediction_accuracy = (float)c->predictions_correct /
                             (float)c->predictions_scored;
    c->prediction_pending = false;
}

float cognition_get_accuracy(Cognition* c) {
    return c ? c->prediction_accuracy : -1.0f;
}

/* Milestone D/D5: shared credit assignment for a determined
 * outcome (steps 2-9 of the outcome router). The caller decides
 * `occurred` -- the terminal router from user text, the reactor
 * entry from a typed observation -- and has already run the
 * metacognition expiry sweep; everything after that decision is
 * identical in both modes, so the two entries cannot drift.
 * Returns 1 when the outcome was scored, 0 when it was not (an
 * expired prediction or a missing relation; the pending slot is
 * freed either way). A failure in any step after scoring is
 * counted in cognition_outcome_failure_count, never fatal, and
 * never rolls back the score. */
static int cognition_apply_scored_outcome(Cognition* c, int occurred) {
    long prediction_id = cognition_pending_prediction_id;

    /* Step 2: the pending prediction must still be open. An expired
     * prediction is never scored, and its pending slot is freed so
     * prediction creation cannot wedge. The outcome is reported to
     * metacognition, which counts it as an orphan (no open
     * prediction to match) and does not record it. */
    if (!metacognition_prediction_open(prediction_id)) {
        metacognition_observe_outcome(prediction_id, occurred);
        c->prediction_pending = false;
        cognition_pending_prediction_id = 0;
        cognition_pending_from[0] = '\0';
        cognition_pending_to[0] = '\0';
        return 0;
    }

    /* Step 3: find the scored relation and capture the strength
     * before the update (the strength that produced the
     * prediction) for the encoder. Only a causal relation can be
     * scored; inferred relations are never updated. */
    float strength_before = -1.0f;
    int relation_index = -1;
    for (int i = 0; i < c->relation_count; i++) {
        if (strcmp(c->relations[i].from, cognition_pending_from) == 0 &&
            strcmp(c->relations[i].to, cognition_pending_to) == 0 &&
            strcmp(c->relations[i].type, "causal") == 0) {
            relation_index = i;
            strength_before = c->relations[i].strength;
            break;
        }
    }
    if (relation_index < 0 || !isfinite(strength_before)) {
        /* The relation is gone (or was never causal): score the
         * outcome for the counters and calibration, but there is
         * nothing to update. */
        cognition_record_prediction_outcome(c, c->last_prediction, occurred ? true : false);
        metacognition_observe_outcome(prediction_id, occurred);
        c->prediction_pending = false;
        cognition_pending_prediction_id = 0;
        cognition_pending_from[0] = '\0';
        cognition_pending_to[0] = '\0';
        return 0;
    }

    /* Step 4: score the outcome (counters + accuracy). This is the
     * one scoring site for a terminal prediction; it refuses
     * double-scoring by construction (it requires a pending
     * prediction and an exact string match). */
    cognition_record_prediction_outcome(c, c->last_prediction, occurred ? true : false);

    /* Step 5: forward the outcome to metacognition, which records
     * exactly one calibration entry for the scored outcome. No
     * separate calibration_record call here: that would
     * double-record every scored outcome. */
    metacognition_observe_outcome(prediction_id, occurred);
    cognition_pending_prediction_id = 0;

    /* Step 6: the credit-assignment update (DQ3): ±0.05, clamped
     * to [0,1]. Only the causal relation the prediction came from
     * moves. */
    float strength_after = strength_before + (occurred ? 0.05f : -0.05f);
    strength_after = fminf(1.0f, fmaxf(0.0f, strength_after));
    /* Repeated decimal updates can land a few ULPs either side of a
     * policy boundary (for example 0.5 - 8 * 0.05 < 0.1). Snap only
     * values within numerical noise so eligibility follows the intended
     * discrete learning rule, not accumulated representation error. */
    if (fabsf(strength_after - COGNITION_PREDICTION_FLOOR) <= 1e-6f)
        strength_after = COGNITION_PREDICTION_FLOOR;
    if (fabsf(1.0f - strength_after) <= 1e-6f) strength_after = 1.0f;
    if (fabsf(strength_after) <= 1e-6f) strength_after = 0.0f;
    c->relations[relation_index].strength = strength_after;

    /* Step 7: log the scored outcome as a learning experience
     * through the bridge, the single entry point for
     * learning_add_experience. A failure here is counted, not
     * fatal, and never rolls back the score. */
    {
        float enc_in[8], enc_out[4];
        if (learning_encode_scored_outcome(c, cognition_pending_from,
                                           cognition_pending_to,
                                           strength_before, strength_after,
                                           occurred ? true : false,
                                           enc_in, enc_out) == 0) {
            learning_log_experience(enc_in, enc_out, occurred ? 1.0f : 0.0f);
        } else {
            cognition_outcome_failure_count++;
        }
    }

    /* Step 8 (D2): adapt the learning rate from the scored
     * outcomes, and bank the outcome in the UCB policy. Both are
     * best-effort: a failure is counted, not fatal. A correct
     * outcome banks a UCB reward of 1.0; an incorrect outcome banks
     * 0.0 (the absence of reward is the signal, not a penalty). */
    if (c->predictions_scored > 0) {
        float utility_ratio = (float)c->predictions_correct / (float)c->predictions_scored;
        if (learning_adapt_rate(learning_module_state(), utility_ratio) != 0) {
            cognition_outcome_failure_count++;
        }
    }
    if (cognition_pending_to[0] != '\0') {
        if (curiosity_record_outcome(cognition_pending_to, occurred ? 1.0f : 0.0f) != 0) {
            cognition_outcome_failure_count++;
        }
    }

    /* Step 9 (D2): a scored correct outcome practices the skill
     * named by the prediction's consequent. A scored incorrect
     * outcome does not practice (and does not un-practice). The
     * skill is acquired on first practice at the 0.1 floor. The
     * practice is recorded as a scored success
     * (learning_record_scored_practice), which is the separately
     * validated feedback that grows proficiency; bare practice
     * (learning_practice_skill) records only and never grows it
     * (merged #125 rule). */
    if (occurred && cognition_pending_to[0] != '\0') {
        LearningState* l = learning_module_state();
        if (learning_get_skill_proficiency(l, cognition_pending_to) == 0.0f) {
            learning_acquire_skill(l, cognition_pending_to);
        }
        if (learning_record_scored_practice(l, cognition_pending_to) != 0) {
            cognition_outcome_failure_count++;
        }
    }

    cognition_pending_from[0] = '\0';
    cognition_pending_to[0] = '\0';
    return 1;
}

/* Milestone D: the terminal outcome router (design §4.7). Scores a
 * pending prediction from the user's input and applies the
 * credit-assignment rules (DQ3). Deterministic: no rand() here.
 *
 * Outcome sources, in order: (1) explicit feedback ("feedback:
 * good" -> occurred, "feedback: bad" -> not occurred; any other
 * feedback text is not an outcome); (2) a negation match ("not
 * <to>" in the input -> not occurred, checked before the consequent
 * match because "not wet" contains "wet"); (3) a consequent match
 * (<to> in the input -> occurred). A different consequent is NOT
 * an outcome: the prediction stays pending and expires via
 * metacognition's 60 s timeout (expired is not incorrect).
 *
 * Returns 1 when an outcome was scored, 0 when no outcome was
 * scored (no pending prediction, no outcome in the input, an
 * expired prediction, or a missing relation), -1 on invalid
 * arguments. A failure in any step after scoring is counted in
 * cognition_outcome_failure_count, never fatal, and never rolls
 * back the score. */
int cognition_process_outcome(Cognition* c, const char* input) {
    if (!c || !input) return -1;
    if (!c->prediction_pending) {
        /* No pending prediction: only explicit feedback is an
         * outcome here (a consequent match needs a pending `to`).
         * Report it as an orphan so the feedback is counted, not
         * silently dropped. The next id is guaranteed unobserved
         * (ids are observed only at prediction creation), so
         * metacognition counts it as an orphan and records
         * nothing. */
        if (strncmp(input, "feedback:", 9) == 0) {
            const char* rating = input + 9;
            while (*rating == ' ' || *rating == '\t') ++rating;
            int occurred = -1;
            if (strcmp(rating, "good") == 0) occurred = 1;
            else if (strcmp(rating, "bad") == 0) occurred = 0;
            if (occurred >= 0) {
                metacognition_observe_outcome(cognition_next_prediction_id, occurred);
            }
        }
        return 0;
    }
    /* Expire stale open predictions first, so a timed-out pending
     * prediction is recognised as expired (not wrong) below. */
    metacognition_run(metacognition_module_state());

    /* Step 1: determine the outcome. */
    int occurred = -1; /* -1 = no outcome in this input */
    if (strncmp(input, "feedback:", 9) == 0) {
        const char* rating = input + 9;
        while (*rating == ' ' || *rating == '\t') ++rating;
        if (strcmp(rating, "good") == 0) occurred = 1;
        else if (strcmp(rating, "bad") == 0) occurred = 0;
    }
    if (occurred < 0 && cognition_pending_to[0] != '\0') {
        char negated[32];
        safe_snprintf(negated, sizeof(negated), "not %s", cognition_pending_to);
        if (strstr(input, negated) != NULL) {
            occurred = 0;
        } else if (strstr(input, cognition_pending_to) != NULL) {
            occurred = 1;
        }
    }
    if (occurred < 0) return 0; /* no outcome: leave pending */

    return cognition_apply_scored_outcome(c, occurred);
}

/* Milestone D5: the reactor outcome entry. A typed observation
 * whose source name exactly equals the pending prediction's
 * consequent counts as that consequent occurring; the shared
 * credit-assignment steps above do the rest. The observation's
 * measured value is not evaluated and negation is not expressible
 * from a sensor, so this entry only ever scores "occurred": a
 * non-matching source leaves the prediction pending (it expires
 * via metacognition's timeout, and expired is not incorrect).
 * Seq/timestamp/sensor-id validation and replay detection stay
 * with cognition_handle_message, the production caller; this
 * entry re-checks only the typed fields it relies on. */
int cognition_score_observation_outcome(Cognition* c, const Observation* obs) {
    if (!c || !obs) return -1;
    if (obs->magic != OBSERVATION_MAGIC || obs->modality != OBS_SENSOR ||
        obs->source[0] == '\0' ||
        memchr(obs->source, '\0', sizeof(obs->source)) == NULL ||
        !isfinite(obs->value) || !isfinite(obs->precision) ||
        obs->precision < 0.0f) {
        return -1;
    }
    if (!c->prediction_pending || cognition_pending_to[0] == '\0') return 0;
    /* Expire stale open predictions first, mirroring the terminal
     * router, so a timed-out pending prediction is recognised as
     * expired (not scored) by the shared steps. */
    metacognition_run(metacognition_module_state());
    if (strcmp(obs->source, cognition_pending_to) != 0) {
        return 0; /* not this prediction's consequent: leave pending */
    }
    return cognition_apply_scored_outcome(c, 1);
}

int cognition_wm_count(Cognition* c) {
    (void)c;
    WorkingMemory* wm = working_memory_module_state();
    return wm ? wm_count(wm) : 0;
}

int cognition_episodic_count(Cognition* c) {
    (void)c;
    EpisodicMemoryState* em = episodic_memory_module_state();
    return em ? episodic_memory_count(em) : 0;
}

int cognition_counterfactual_count(Cognition* c) {
    (void)c;
    CounterFactualState* cs = counter_factual_module_state();
    return cs ? counter_factual_count(cs) : 0;
}

float cognition_curiosity_drive(Cognition* c) {
    (void)c;
    curiosity_state* cs = curiosity_get();
    return cs ? cs->drive_level : 0.0f;
}

float cognition_attention_span(Cognition* c) {
    (void)c;
    AttentionState* attn = attention_module_state();
    return attn ? attention_get_current(attn) : 0.0f;
}

int cognition_episodic_recall(Cognition* c, const char* query, char* out, int out_size) {
    (void)c;
    if (!query || !out || out_size <= 0) return 0;
    EpisodicMemoryState* em = episodic_memory_module_state();
    if (!em) return 0;
    int ids[8];
    int count = episodic_memory_recall_by_similarity(em, query, ids, 8);
    if (count == 0) {
        safe_snprintf(out, (size_t)out_size, "No memories match '%s'", query);
        return 0;
    }
    char buf[256];
    buf[0] = '\0';
    for (int i = 0; i < count && i < 3; i++) {
        const EpisodicMemoryEntry* e = episodic_memory_get(em, ids[i]);
        if (e) {
            char tmp[128];
            safe_snprintf(tmp, sizeof(tmp), "[%s] %s\n", e->source, e->event);
            safe_strcat(buf, tmp, sizeof(buf));
        }
    }
    safe_strcpy(out, buf, (size_t)out_size);
    return count;
}

Cognition* cognition_module_state(void) {
    return &cognition_state;
}

Module* cognition_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "cognition", &cognition_state, cognition_init, cognition_run, NULL);
    }
    return &m;
}
