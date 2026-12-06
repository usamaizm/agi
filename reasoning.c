#include "reasoning.h"
#include <stdio.h>
#include <string.h>
#include <time.h>
#include <math.h>

static float clamp_probability(float value) {
    if (value < 0.0f) return 0.0f;
    if (value > 1.0f) return 1.0f;
    return value;
}

static int valid_counts(const ReasoningState* r) {
    return r && r->inference_count >= 0 && r->inference_count <= MAX_INFERENCES &&
           r->conclusion_count >= 0 && r->conclusion_count <= MAX_CONCLUSIONS &&
           r->chain_count >= 0 && r->chain_count <= MAX_CHAINS &&
           r->hypothesis_count >= 0 && r->hypothesis_count <= MAX_HYPOTHESES &&
           r->evidence_count >= 0 && r->evidence_count <= MAX_EVIDENCE &&
           r->adv_conclusion_count >= 0 &&
           r->adv_conclusion_count <= MAX_ADVANCED_CONCLUSIONS;
}

void reasoning_infer(ReasoningState* r, const char* premise, const char* conclusion, float confidence) {
    if (!r || !premise || !conclusion || premise[0] == '\0' ||
        conclusion[0] == '\0' || strlen(premise) >= sizeof(r->inferences[0].premise) ||
        strlen(conclusion) >= sizeof(r->inferences[0].conclusion) ||
        !isfinite(confidence) || r->inference_count < 0 ||
        r->inference_count >= MAX_INFERENCES) return;
    
    strncpy(r->inferences[r->inference_count].premise, premise, 63);
    r->inferences[r->inference_count].premise[63] = '\0';
    strncpy(r->inferences[r->inference_count].conclusion, conclusion, 63);
    r->inferences[r->inference_count].conclusion[63] = '\0';
    if (confidence < 0.0f) confidence = 0.0f;
    if (confidence > 1.0f) confidence = 1.0f;
    r->inferences[r->inference_count].confidence = confidence;
    r->inferences[r->inference_count].timestamp = time(NULL);
    r->inference_count++;
}

void reasoning_draw_conclusions(ReasoningState* r) {
    if (!r || r->inference_count < 0 || r->inference_count > MAX_INFERENCES ||
        r->conclusion_count < 0 || r->conclusion_count > MAX_CONCLUSIONS) return;

    /* Conclusions may only originate in explicit, recorded inferences.
     * Fact counts and training-iteration counts are not evidence for claims. */
    for (int i = 0; i < r->inference_count && r->conclusion_count < MAX_CONCLUSIONS; i++) {
        const Inference* inference = &r->inferences[i];
        if (!isfinite(inference->confidence) || inference->confidence <= 0.6f ||
            inference->premise[0] == '\0' || inference->conclusion[0] == '\0') continue;

        int exists = 0;
        for (int j = 0; j < r->conclusion_count; j++) {
            if (r->conclusions[j].source_inference == i ||
                strcmp(r->conclusions[j].conclusion, inference->conclusion) == 0) {
                exists = 1;
                break;
            }
        }
        if (exists) continue;

        Conclusion* conclusion = &r->conclusions[r->conclusion_count++];
        strncpy(conclusion->conclusion, inference->conclusion,
                sizeof(conclusion->conclusion) - 1);
        conclusion->conclusion[sizeof(conclusion->conclusion) - 1] = '\0';
        conclusion->confidence = inference->confidence;
        conclusion->source_inference = i;
        conclusion->timestamp = time(NULL);
    }
}

void reasoning_build_chain(ReasoningState* r) {
    if (!valid_counts(r) || r->inference_count < 2 ||
        r->chain_count >= MAX_CHAINS) return;

    for (int start = 0; start < r->inference_count && r->chain_count < MAX_CHAINS; ++start) {
        const Inference* first = &r->inferences[start];
        if (!isfinite(first->confidence) || first->confidence <= 0.5f ||
            first->premise[0] == '\0' || first->conclusion[0] == '\0') continue;

        InferenceChain candidate = {0};
        bool used[MAX_INFERENCES] = {false};
        int current = start;
        float strength = 1.0f;

        while (current >= 0 && candidate.length < 32) {
            const Inference* item = &r->inferences[current];
            if (used[current] || !isfinite(item->confidence) ||
                item->confidence <= 0.5f || item->conclusion[0] == '\0') break;
            used[current] = true;
            strncpy(candidate.chain[candidate.length], item->conclusion,
                    sizeof(candidate.chain[candidate.length]) - 1);
            candidate.chain[candidate.length][sizeof(candidate.chain[0]) - 1] = '\0';
            ++candidate.length;
            strength *= item->confidence;

            int next = -1;
            float next_confidence = 0.5f;
            for (int j = 0; j < r->inference_count; ++j) {
                const Inference* possible = &r->inferences[j];
                if (used[j] || strcmp(possible->premise, item->conclusion) != 0 ||
                    !isfinite(possible->confidence) || possible->confidence <= 0.5f ||
                    possible->confidence <= next_confidence) continue;
                next = j;
                next_confidence = possible->confidence;
            }
            current = next;
        }

        if (candidate.length < 2) continue;
        candidate.strength = strength;
        int duplicate = 0;
        for (int i = 0; i < r->chain_count && !duplicate; ++i) {
            if (r->chains[i].length != candidate.length) continue;
            duplicate = 1;
            for (int j = 0; j < candidate.length; ++j) {
                if (strcmp(r->chains[i].chain[j], candidate.chain[j]) != 0) {
                    duplicate = 0;
                    break;
                }
            }
        }
        if (!duplicate) r->chains[r->chain_count++] = candidate;
    }
}

void reasoning_init(void* state) {
    ReasoningState* r = (ReasoningState*)state;
    if (!r) return;
    memset(r, 0, sizeof(*r));
    r->thought_count = 0;
    r->current_thought = 0;
    r->inference_count = 0;
    r->conclusion_count = 0;
    r->chain_count = 0;
    r->reasoning_depth = 0.5f;
    r->logic_confidence = 0.5f;

    /* Hypothesis/evidence side (formerly advanced_reasoning_init). */
    r->hypothesis_count = 0;
    r->active_hypothesis = -1;
    r->adv_conclusion_count = 0;
    r->evidence_count = 0;
    r->current_reasoning_mode = REASONING_DEDUCTIVE;
    r->deduction_threshold = 0.8f;
    r->induction_threshold = 0.6f;
    r->total_reasonings = 0;
    r->successful_reasonings = 0;

    /* Strategy tracking (formerly meta_reasoning_init). */
    r->strategy_count = 4;
    r->active_strategy = 0;
    r->meta_confidence = 0.5f;
    r->last_evaluation = time(NULL);

    strncpy(r->strategies[0].name, "deductive", 31);
    r->strategies[0].name[31] = '\0';
    r->strategies[0].effectiveness = 0.5f;
    r->strategies[0].use_count = 0;
    r->strategies[0].last_used = time(NULL);

    strncpy(r->strategies[1].name, "inductive", 31);
    r->strategies[1].name[31] = '\0';
    r->strategies[1].effectiveness = 0.5f;
    r->strategies[1].use_count = 0;
    r->strategies[1].last_used = time(NULL);

    strncpy(r->strategies[2].name, "abductive", 31);
    r->strategies[2].name[31] = '\0';
    r->strategies[2].effectiveness = 0.5f;
    r->strategies[2].use_count = 0;
    r->strategies[2].last_used = time(NULL);

    strncpy(r->strategies[3].name, "analogical", 31);
    r->strategies[3].name[31] = '\0';
    r->strategies[3].effectiveness = 0.5f;
    r->strategies[3].use_count = 0;
    r->strategies[3].last_used = time(NULL);

    reasoning_think(r, "initialized");
    reasoning_think(r, "ready_to_reason");
}

void reasoning_run(void* state) {
    ReasoningState* r = (ReasoningState*)state;
    if (!valid_counts(r)) return;

    /* A module tick is deterministic bookkeeping, not a source of evidence
     * or permission to emit an action. Only explicit inputs create inferences. */
    reasoning_draw_conclusions(r);
    reasoning_build_chain(r);
}

void reasoning_cleanup(void* state) {
    ReasoningState* r = (ReasoningState*)state;
    if (!r) return;
    printf("[Reasoning] Hypotheses: %d, Conclusions: %d, Evidence: %d\n",
           r->hypothesis_count, r->adv_conclusion_count, r->evidence_count);
    printf("[Reasoning] Total reasonings: %d, Success rate: %.2f%%\n",
           r->total_reasonings,
           r->total_reasonings > 0
               ? (r->successful_reasonings * 100.0f / r->total_reasonings) : 0.0f);
    if (r->strategy_count > 0 && r->strategy_count <= MAX_STRATEGIES &&
        r->active_strategy >= 0 && r->active_strategy < r->strategy_count) {
        printf("[Reasoning] Active strategy: %s (eff: %.2f)\n",
               r->strategies[r->active_strategy].name,
               r->strategies[r->active_strategy].effectiveness);
    }
}

int reasoning_add_hypothesis(ReasoningState* r, const char* claim, float confidence) {
    if (!r || !claim || claim[0] == '\0' || !isfinite(confidence) ||
        r->hypothesis_count < 0 || r->hypothesis_count >= MAX_HYPOTHESES) return -1;
    ReasoningHypothesis* h = &r->hypotheses[r->hypothesis_count];
    memset(h, 0, sizeof(*h));
    strncpy(h->claim, claim, sizeof(h->claim) - 1);
    h->confidence = clamp_probability(confidence);
    h->created_at = time(NULL);
    ++r->hypothesis_count;
    return r->hypothesis_count - 1;
}

int reasoning_add_evidence(ReasoningState* r, const char* description, float weight) {
    if (!r || !description || description[0] == '\0' || !isfinite(weight) ||
        weight < 0.0f || weight > 1.0f ||
        r->evidence_count < 0 || r->evidence_count >= MAX_EVIDENCE) return -1;
    Evidence* e = &r->evidence[r->evidence_count];
    memset(e, 0, sizeof(*e));
    strncpy(e->description, description, sizeof(e->description) - 1);
    e->weight = weight;
    e->timestamp = time(NULL);
    e->hypothesis_index = -1;
    e->supports = 0;
    ++r->evidence_count;
    return r->evidence_count - 1;
}

int reasoning_add_evidence_for_hypothesis(ReasoningState* r, int hypothesis_index,
                                          const char* description, float weight,
                                          bool supports) {
    if (!valid_counts(r) || hypothesis_index < 0 ||
        hypothesis_index >= r->hypothesis_count) return -1;
    int index = reasoning_add_evidence(r, description, weight);
    if (index < 0) return -1;
    r->evidence[index].hypothesis_index = hypothesis_index;
    r->evidence[index].supports = supports ? 1 : -1;
    return index;
}

int reasoning_add_adv_conclusion(ReasoningState* r, const char* statement,
                                 AdvancedReasoningType type, float certainty) {
    if (!r || !statement || statement[0] == '\0' || !isfinite(certainty) ||
        type < REASONING_DEDUCTIVE || type > REASONING_CAUSAL ||
        r->adv_conclusion_count < 0 ||
        r->adv_conclusion_count >= MAX_ADVANCED_CONCLUSIONS) return -1;
    AdvancedConclusion* c = &r->adv_conclusions[r->adv_conclusion_count];
    memset(c, 0, sizeof(*c));
    strncpy(c->statement, statement, sizeof(c->statement) - 1);
    c->type = type;
    c->certainty = clamp_probability(certainty);
    c->timestamp = time(NULL);
    ++r->adv_conclusion_count;
    return r->adv_conclusion_count - 1;
}

int reasoning_verify_hypothesis(ReasoningState* r, int hypothesis_index) {
    if (!valid_counts(r) || hypothesis_index < 0 ||
        hypothesis_index >= r->hypothesis_count) return -1;

    ReasoningHypothesis* h = &r->hypotheses[hypothesis_index];
    float support = 0.0f;
    float contradiction = 0.0f;
    int support_count = 0;
    int contradiction_count = 0;

    for (int i = 0; i < r->evidence_count; ++i) {
        const Evidence* e = &r->evidence[i];
        if (e->hypothesis_index != hypothesis_index ||
            (e->supports != 1 && e->supports != -1) ||
            !isfinite(e->weight) || e->weight < 0.0f || e->weight > 1.0f) continue;
        if (e->supports > 0) {
            support += e->weight;
            ++support_count;
        } else {
            contradiction += e->weight;
            ++contradiction_count;
        }
    }

    h->support_count = support_count;
    h->contradiction_count = contradiction_count;
    h->confidence = clamp_probability(0.5f + support - contradiction);
    float threshold = isfinite(r->deduction_threshold)
        ? clamp_probability(r->deduction_threshold) : 0.8f;
    h->verified = support_count > 0 && support >= threshold &&
                  support > contradiction && contradiction < 0.2f;
    return h->verified ? 0 : -1;
}

int reasoning_deduct(ReasoningState* r, int hypothesis_index) {
    if (!valid_counts(r) || hypothesis_index < 0 ||
        hypothesis_index >= r->hypothesis_count) return -1;
    if (reasoning_verify_hypothesis(r, hypothesis_index) != 0) return -1;
    if (r->adv_conclusion_count >= MAX_ADVANCED_CONCLUSIONS) return -1;

    ReasoningHypothesis* h = &r->hypotheses[hypothesis_index];
    int index = reasoning_add_adv_conclusion(r, h->claim,
                                              REASONING_DEDUCTIVE, h->confidence);
    if (index < 0) return -1;
    r->adv_conclusions[index].source_hypothesis = h;
    r->current_reasoning_mode = REASONING_DEDUCTIVE;
    ++r->total_reasonings;
    ++r->successful_reasonings;
    return 0;
}

int reasoning_induce(ReasoningState* r) {
    if (!valid_counts(r) || r->evidence_count < 2 ||
        r->adv_conclusion_count >= MAX_ADVANCED_CONCLUSIONS) return -1;

    for (int i = 0; i < r->hypothesis_count; ++i) {
        int supporting = 0;
        for (int j = 0; j < r->evidence_count; ++j) {
            if (r->evidence[j].hypothesis_index == i && r->evidence[j].supports == 1)
                ++supporting;
        }
        if (supporting < 2 || reasoning_verify_hypothesis(r, i) != 0) continue;

        ReasoningHypothesis* h = &r->hypotheses[i];
        int index = reasoning_add_adv_conclusion(r, h->claim,
                                                  REASONING_INDUCTIVE, h->confidence);
        if (index < 0) return -1;
        r->adv_conclusions[index].source_hypothesis = h;
        r->current_reasoning_mode = REASONING_INDUCTIVE;
        ++r->total_reasonings;
        ++r->successful_reasonings;
        return 0;
    }
    return -1;
}

/* These modes need explicit candidate sets/relations. The legacy functions
 * fabricated explanations or analogies from unrelated strings, so they now
 * fail closed until those inputs are represented in the data model. */
int reasoning_abduce(ReasoningState* r) {
    (void)r;
    return -1;
}

int reasoning_analogize(ReasoningState* r, int from_hypothesis) {
    (void)r;
    (void)from_hypothesis;
    return -1;
}

int reasoning_infer_causal(ReasoningState* r, int cause_idx, int effect_idx) {
    (void)r;
    (void)cause_idx;
    (void)effect_idx;
    return -1;
}

void reasoning_think(ReasoningState* r, const char* thought) {
    if (!r || !thought || thought[0] == '\0' ||
        r->thought_count < 0 || r->thought_count >= MAX_THOUGHTS) return;
    strncpy(r->thoughts[r->thought_count], thought,
            sizeof(r->thoughts[r->thought_count]) - 1);
    r->thoughts[r->thought_count][sizeof(r->thoughts[0]) - 1] = '\0';
    r->current_thought = r->thought_count++;
}

const char* reasoning_get(ReasoningState* r) {
    if (!r || r->thought_count <= 0 || r->thought_count > MAX_THOUGHTS ||
        r->current_thought < 0 || r->current_thought >= r->thought_count) return NULL;
    return r->thoughts[r->current_thought];
}

static ReasoningState state = {0};

ReasoningState* reasoning_module_state(void) {
    return &state;
}

Module* reasoning_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "reasoning", &state, reasoning_init, reasoning_run, reasoning_cleanup);
    }
    return &m;
}
