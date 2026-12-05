#include "advanced_reasoning.h"
#include "module.h"
#include <stdio.h>
#include <string.h>
#include <time.h>
#include <stdlib.h>

static AdvancedReasoningState advanced_reasoning_state = {0};

void advanced_reasoning_init(void* state) {
    AdvancedReasoningState* r = (AdvancedReasoningState*)state;
    r->hypothesis_count = 0;
    r->active_hypothesis = -1;
    r->conclusion_count = 0;
    r->evidence_count = 0;
    r->current_reasoning_mode = (AdvancedReasoningType)REASONING_DEDUCTIVE;
    r->deduction_threshold = 0.8f;
    r->induction_threshold = 0.6f;
    r->total_reasonings = 0;
    r->successful_reasonings = 0;
    printf("[AdvancedReasoning] Module initialized\n");
}

void advanced_reasoning_run(void* state) {
    AdvancedReasoningState* r = (AdvancedReasoningState*)state;
    SystemContext* ctx = agi_context();
    if (!r || !ctx) return;

    if (r->conclusion_count > 0) {
        float avg_certainty = 0.0f;
        for (int i = 0; i < r->conclusion_count; i++) {
            avg_certainty += r->conclusions[i].certainty;
        }
        avg_certainty /= r->conclusion_count;

        if (avg_certainty > 0.7f) {
            emit_action(ctx, 1, avg_certainty * 0.15f, 10);
        }
    }
}

void advanced_reasoning_cleanup(void* state) {
    AdvancedReasoningState* r = (AdvancedReasoningState*)state;
    if (r) {
        printf("[AdvancedReasoning] Hypotheses: %d, Conclusions: %d, Evidence: %d\n",
               r->hypothesis_count, r->conclusion_count, r->evidence_count);
        printf("[AdvancedReasoning] Total reasonings: %d, Success rate: %.2f%%\n",
               r->total_reasonings,
               r->total_reasonings > 0 ? (r->successful_reasonings * 100.0f / r->total_reasonings) : 0);
    }
}

int advanced_reasoning_add_hypothesis(AdvancedReasoningState* r, const char* claim, float confidence) {
    if (!r || !claim || r->hypothesis_count >= MAX_HYPOTHESES) return -1;

    ARHypothesis* h = &r->hypotheses[r->hypothesis_count++];
    strncpy(h->claim, claim, 63);
    h->confidence = confidence;
    h->support_count = 0;
    h->contradiction_count = 0;
    h->created_at = time(NULL);
    h->verified = false;

    r->total_reasonings++;
    return r->hypothesis_count - 1;
}

int advanced_reasoning_add_evidence(AdvancedReasoningState* r, const char* description, float weight) {
    if (!r || !description || r->evidence_count >= MAX_EVIDENCE) return -1;

    AREvidence* e = &r->evidence[r->evidence_count++];
    strncpy(e->description, description, 63);
    e->weight = weight;
    e->timestamp = time(NULL);
    e->used = false;

    return r->evidence_count - 1;
}

int advanced_reasoning_add_conclusion(AdvancedReasoningState* r, const char* statement, AdvancedReasoningType type, float certainty) {
    if (!r || !statement || r->conclusion_count >= MAX_ADVANCED_CONCLUSIONS) return -1;

    ARAdvancedConclusion* c = &r->conclusions[r->conclusion_count++];
    strncpy(c->statement, statement, 127);
    c->type = type;
    c->certainty = certainty;
    c->source_hypothesis = NULL;
    c->timestamp = time(NULL);

    return r->conclusion_count - 1;
}

int advanced_reasoning_verify_hypothesis(AdvancedReasoningState* r, int hypothesis_index) {
    if (!r || hypothesis_index < 0 || hypothesis_index >= r->hypothesis_count) return -1;

    ARHypothesis* h = &r->hypotheses[hypothesis_index];
    float support = 0.0f;
    float contradiction = 0.0f;

    for (int i = 0; i < r->evidence_count; i++) {
        if (!r->evidence[i].used) {
            if (r->evidence[i].weight > 0.5f) {
                support += r->evidence[i].weight;
            } else {
                contradiction += r->evidence[i].weight;
            }
        }
    }

    h->support_count = (int)support;
    h->contradiction_count = (int)contradiction;

    if (support > r->deduction_threshold && contradiction < 0.2f) {
        h->verified = true;
        r->successful_reasonings++;
    }

    return h->verified ? 0 : -1;
}

int advanced_reasoning_deduct(AdvancedReasoningState* r, int hypothesis_index) {
    if (!r || hypothesis_index < 0 || hypothesis_index >= r->hypothesis_count) return -1;

    r->current_reasoning_mode = (AdvancedReasoningType)REASONING_DEDUCTIVE;
    ARHypothesis* h = &r->hypotheses[hypothesis_index];

    if (h->confidence >= r->deduction_threshold) {
        char conclusion[128];
        snprintf(conclusion, 127, "Concluded from: %s", h->claim);
        advanced_reasoning_add_conclusion(r, conclusion, REASONING_DEDUCTIVE, h->confidence);
        r->successful_reasonings++;
    }

    r->total_reasonings++;
    return 0;
}

int advanced_reasoning_induce(AdvancedReasoningState* r) {
    if (!r || r->evidence_count < 2) return -1;

    r->current_reasoning_mode = (AdvancedReasoningType)REASONING_INDUCTIVE;

    float total_weight = 0.0f;
    for (int i = 0; i < r->evidence_count; i++) {
        total_weight += r->evidence[i].weight;
    }

    float average = total_weight / r->evidence_count;

    if (average >= r->induction_threshold) {
        char conclusion[128];
        snprintf(conclusion, 127, "Induced from %d evidence points (avg weight: %.2f)",
                 r->evidence_count, average);
        advanced_reasoning_add_conclusion(r, conclusion, REASONING_INDUCTIVE, average);
        r->successful_reasonings++;
    }

    r->total_reasonings++;
    return 0;
}

int advanced_reasoning_abduce(AdvancedReasoningState* r) {
    if (!r || r->conclusion_count == 0) return -1;

    r->current_reasoning_mode = (AdvancedReasoningType)REASONING_ABDUCTIVE;

    float best_certainty = 0.0f;
    int best_idx = -1;

    for (int i = 0; i < r->conclusion_count; i++) {
        if (r->conclusions[i].certainty > best_certainty) {
            best_certainty = r->conclusions[i].certainty;
            best_idx = i;
        }
    }

    if (best_idx >= 0) {
        char explanation[128];
        snprintf(explanation, 127, "Best explanation: %s", r->conclusions[best_idx].statement);
        advanced_reasoning_add_conclusion(r, explanation, REASONING_ABDUCTIVE, best_certainty * 0.8f);
        r->successful_reasonings++;
    }

    r->total_reasonings++;
    return 0;
}

int advanced_reasoning_analogize(AdvancedReasoningState* r, int from_hypothesis) {
    if (!r || from_hypothesis < 0 || from_hypothesis >= r->hypothesis_count) return -1;

    r->current_reasoning_mode = (AdvancedReasoningType)REASONING_ANALOGICAL;
    ARHypothesis* from = &r->hypotheses[from_hypothesis];

    char conclusion[128];
    snprintf(conclusion, 127, "Analogous to: %s", from->claim);
    advanced_reasoning_add_conclusion(r, conclusion, REASONING_ANALOGICAL, from->confidence * 0.7f);

    r->successful_reasonings++;
    r->total_reasonings++;
    return 0;
}

int advanced_reasoning_infer_causal(AdvancedReasoningState* r, int cause_idx, int effect_idx) {
    if (!r || cause_idx < 0 || cause_idx >= r->hypothesis_count ||
        effect_idx < 0 || effect_idx >= r->hypothesis_count) return -1;

    r->current_reasoning_mode = (AdvancedReasoningType)REASONING_CAUSAL;

    char conclusion[128];
    snprintf(conclusion, 127, "Cause: %s -> Effect: %s",
             r->hypotheses[cause_idx].claim, r->hypotheses[effect_idx].claim);
    advanced_reasoning_add_conclusion(r, conclusion, (AdvancedReasoningType)REASONING_CAUSAL,
                                 (r->hypotheses[cause_idx].confidence + r->hypotheses[effect_idx].confidence) / 2.0f);

    r->successful_reasonings++;
    r->total_reasonings++;
    return 0;
}

AdvancedReasoningState* advanced_reasoning_module_state(void) {
    return &advanced_reasoning_state;
}

Module* advanced_reasoning_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "advanced_reasoning", &advanced_reasoning_state, advanced_reasoning_init, advanced_reasoning_run, advanced_reasoning_cleanup);
    }
    return &m;
}