#include "cognition.h"
#include "module.h"
#include "module_registry.h"
#include "memory_safety.h"
#include "attention.h"
#include "working_memory.h"
#include "episodic_memory.h"
#include "event_bus.h"
#include "counter_factual.h"
#include "curiosity.h"
#include "persistence.h"
#include "memory.h"
#include "observation.h"
#include "theory_of_mind.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <limits.h>
#include <time.h>

static Cognition cognition_state = {0};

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
}

static void add_concept(Cognition* c, const char* name, PerceptType type) {
    if (c->concept_count >= MAX_CONCEPTS) return;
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

void cognition_update_working_memory(Cognition* c) {
    if (!c) return;
    WorkingMemory* wm = working_memory_module_state();
    if (!wm) return;

    for (int i = 0; i < c->concept_count; i++) {
        if (c->concepts[i].activation > 0.4f) {
            wm_add_chunk(wm, c->concepts[i].name, c->concepts[i].activation);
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
    if (!c || !input) return;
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

int cognition_handle_message(const Message* msg) {
    /* Validation matrix (design §3.3). Any failure returns -1: a
     * supervised failure under the §7 rule, with no cycle and no
     * state change. The handler never partially applies an
     * observation. */
    if (!msg || msg->type != MSG_OBSERVATION ||
        msg->size != sizeof(Observation)) {
        return -1;
    }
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

void cognition_goal(Cognition* c) {
    if (!c) return;
    if (c->goal_count == 0) {
        safe_strcpy(c->goals[0].goal_text, "Understand cause-effect patterns", sizeof(c->goals[0].goal_text));
        c->goals[0].priority = 0.8f;
        c->goals[0].active = 1;
        c->goals[0].created = c->cycles;
        c->goal_count = 1;
    }
    if (c->relation_count > 10 && c->goal_count < MAX_PLANS) {
        safe_strcpy(c->goals[c->goal_count].goal_text, "Predict outcomes accurately", sizeof(c->goals[c->goal_count].goal_text));
        c->goals[c->goal_count].priority = 0.9f;
        c->goals[c->goal_count].active = 1;
        c->goals[c->goal_count].created = c->cycles;
        c->goal_count++;
    }
    if (c->curiosity_level > 0.7f && c->goal_count < MAX_PLANS) {
        int has_curiosity_goal = 0;
        for (int i = 0; i < c->goal_count; i++) {
            if (strstr(c->goals[i].goal_text, "explore")) has_curiosity_goal = 1;
        }
        if (!has_curiosity_goal) {
            safe_strcpy(c->goals[c->goal_count].goal_text, "Explore and discover new patterns", sizeof(c->goals[c->goal_count].goal_text));
            c->goals[c->goal_count].priority = c->curiosity_level;
            c->goals[c->goal_count].active = 1;
            c->goals[c->goal_count].created = c->cycles;
            c->goal_count++;
        }
    }
}

void cognition_plan(Cognition* c) {
    if (!c) return;
    if (c->plan_count == 0 && c->goal_count > 0) {
        c->plans[0].step_count = 2;
        safe_strcpy(c->plans[0].steps[0].step_text, "Observe patterns", sizeof(c->plans[0].steps[0].step_text));
        c->plans[0].steps[0].value = 0.5f;
        safe_strcpy(c->plans[0].steps[1].step_text, "Test predictions", sizeof(c->plans[0].steps[1].step_text));
        c->plans[0].steps[1].value = 0.6f;
        c->plans[0].expected_value = 0.55f;
        c->plans[0].created = c->cycles;
        c->plan_count = 1;
    }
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
        }
    }

    WorkingMemory* wm = working_memory_module_state();
    if (wm && wm->chunk_count > 3 && c->goal_count > 0) {
        const char* focused = wm_get_most_active(wm);
        if (focused) attention_top_down(attention_module_state(), focused, 0.2f);
    }
}

void cognition_run(void* state) {
    Cognition* c = (Cognition*)state;
    if (c && c->observation_pending) cognition_cycle(c);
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
            strncat(buf, tmp, sizeof(buf) - strlen(buf) - 1);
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
