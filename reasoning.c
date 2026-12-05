#include "reasoning.h"
#include "knowledge.h"
#include "ai.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <time.h>

void reasoning_infer(ReasoningState* r, const char* premise, const char* conclusion, float confidence) {
    if (!r || !premise || !conclusion || r->inference_count >= MAX_INFERENCES) return;
    
    strncpy(r->inferences[r->inference_count].premise, premise, 63);
    r->inferences[r->inference_count].premise[63] = '\0';
    strncpy(r->inferences[r->inference_count].conclusion, conclusion, 63);
    r->inferences[r->inference_count].conclusion[63] = '\0';
    r->inferences[r->inference_count].confidence = confidence;
    r->inferences[r->inference_count].timestamp = time(NULL);
    r->inference_count++;
}

void reasoning_draw_conclusions(ReasoningState* r) {
    if (!r) return;
    
    KnowledgeState* k = knowledge_module_state();
    AIState* ai = ai_module_state();
    
    if (k && k->fact_count > 5) {
        reasoning_infer(r, "knowledge_exists", "learning_is_working", 0.8f);
    }
    
    if (ai && ai->training_iterations > 100) {
        reasoning_infer(r, "training_completed", "ai_is_learning", 0.7f);
    }
    
    if (k && ai && k->fact_count > 20 && ai->total_error < 1.0f) {
        reasoning_infer(r, "high_knowledge_low_error", "self_improving", 0.9f);
    }
    
    if (r->inference_count > 0 && r->conclusion_count < MAX_CONCLUSIONS) {
        for (int i = 0; i < r->inference_count && r->conclusion_count < MAX_CONCLUSIONS; i++) {
            if (r->inferences[i].confidence > 0.6f) {
                strncpy(r->conclusions[r->conclusion_count].conclusion, 
                        r->inferences[i].conclusion, 63);
                r->conclusions[r->conclusion_count].conclusion[63] = '\0';
                r->conclusions[r->conclusion_count].confidence = r->inferences[i].confidence;
                r->conclusions[r->conclusion_count].source_inference = i;
                r->conclusions[r->conclusion_count].timestamp = time(NULL);
                r->conclusion_count++;
            }
        }
    }
}

void reasoning_build_chain(ReasoningState* r) {
    if (!r || r->inference_count < 2) return;
    
    if (r->chain_count >= MAX_CHAINS) return;
    
    r->chains[r->chain_count].length = 0;
    r->chains[r->chain_count].strength = 0.0f;
    
    for (int i = 0; i < r->inference_count && r->chains[r->chain_count].length < 32; i++) {
        if (r->inferences[i].confidence > 0.5f) {
            strncpy(r->chains[r->chain_count].chain[r->chains[r->chain_count].length],
                    r->inferences[i].conclusion, 63);
            r->chains[r->chain_count].chain[r->chains[r->chain_count].length][63] = '\0';
            r->chains[r->chain_count].length++;
            r->chains[r->chain_count].strength += r->inferences[i].confidence;
        }
    }
    
    if (r->chains[r->chain_count].length > 0) {
        r->chains[r->chain_count].strength /= r->chains[r->chain_count].length;
        r->chain_count++;
    }
}

void reasoning_init(void* state) {
    ReasoningState* r = (ReasoningState*)state;
    r->thought_count = 0;
    r->current_thought = 0;
    r->inference_count = 0;
    r->conclusion_count = 0;
    r->chain_count = 0;
    r->reasoning_depth = 0.5f;
    r->logic_confidence = 0.5f;
    reasoning_think(r, "initialized");
    reasoning_think(r, "ready_to_reason");
}

void reasoning_run(void* state) {
    ReasoningState* r = (ReasoningState*)state;
    SystemContext* ctx = agi_context();
    if (!ctx) return;

    KnowledgeState* k = knowledge_module_state();
    
    if (k && k->fact_count > r->thought_count && (rand() % 100) < 20) {
        char thought[128];
        snprintf(thought, 128, "fact_%d_learned", k->fact_count);
        reasoning_think(r, thought);
    }

    if (r->thought_count > 1 && (rand() % 100) < 5) {
        const char* thought = reasoning_get(r);
        if (thought) {
            emit_action(ctx, 1, 0.2f, 4);
        }
    }
    
    if (rand() % 100 < 10) {
        reasoning_draw_conclusions(r);
    }
    
    if (r->inference_count > 2 && rand() % 100 < 5) {
        reasoning_build_chain(r);
    }
    
    if (r->conclusion_count > 0) {
        r->logic_confidence = 0.5f;
        for (int i = 0; i < r->conclusion_count; i++) {
            r->logic_confidence += r->conclusions[i].confidence;
        }
        r->logic_confidence /= (r->conclusion_count + 1);
    }
}

void reasoning_cleanup(void* state) {
    (void)state;
}

int reasoning_add_hypothesis(ReasoningState* r, const char* claim, float confidence) {
    if (!r || !claim || r->hypothesis_count >= MAX_HYPOTHESES) return -1;
    ReasoningHypothesis* h = &r->hypotheses[r->hypothesis_count++];
    strncpy(h->claim, claim, 63);
    h->claim[63] = '\0';
    h->confidence = confidence;
    h->support_count = 0;
    h->contradiction_count = 0;
    h->created_at = time(NULL);
    h->verified = false;
    r->total_reasonings++;
    return r->hypothesis_count - 1;
}

int reasoning_add_evidence(ReasoningState* r, const char* description, float weight) {
    if (!r || !description || r->evidence_count >= MAX_EVIDENCE) return -1;
    Evidence* e = &r->evidence[r->evidence_count++];
    strncpy(e->description, description, 63);
    e->description[63] = '\0';
    e->weight = weight;
    e->timestamp = time(NULL);
    e->used = false;
    return r->evidence_count - 1;
}

int reasoning_add_adv_conclusion(ReasoningState* r, const char* statement, AdvancedReasoningType type, float certainty) {
    if (!r || !statement || r->adv_conclusion_count >= MAX_ADVANCED_CONCLUSIONS) return -1;
    AdvancedConclusion* c = &r->adv_conclusions[r->adv_conclusion_count++];
    strncpy(c->statement, statement, 127);
    c->statement[127] = '\0';
    c->type = type;
    c->certainty = certainty;
    c->source_hypothesis = NULL;
    c->timestamp = time(NULL);
    return r->adv_conclusion_count - 1;
}

int reasoning_verify_hypothesis(ReasoningState* r, int hypothesis_index) {
    if (!r || hypothesis_index < 0 || hypothesis_index >= r->hypothesis_count) return -1;
    ReasoningHypothesis* h = &r->hypotheses[hypothesis_index];
    float support = 0.0f;
    float contradiction = 0.0f;
    for (int i = 0; i < r->evidence_count; i++) {
        if (!r->evidence[i].used) {
            if (r->evidence[i].weight > 0.5f) support += r->evidence[i].weight;
            else contradiction += r->evidence[i].weight;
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

int reasoning_deduct(ReasoningState* r, int hypothesis_index) {
    if (!r || hypothesis_index < 0 || hypothesis_index >= r->hypothesis_count) return -1;
    r->current_reasoning_mode = REASONING_DEDUCTIVE;
    ReasoningHypothesis* h = &r->hypotheses[hypothesis_index];
    if (h->confidence >= r->deduction_threshold) {
        char conclusion[128];
        snprintf(conclusion, 127, "Concluded from: %s", h->claim);
        reasoning_add_adv_conclusion(r, conclusion, REASONING_DEDUCTIVE, h->confidence);
        r->successful_reasonings++;
    }
    r->total_reasonings++;
    return 0;
}

int reasoning_induce(ReasoningState* r) {
    if (!r || r->evidence_count < 2) return -1;
    r->current_reasoning_mode = REASONING_INDUCTIVE;
    float total_weight = 0.0f;
    for (int i = 0; i < r->evidence_count; i++) total_weight += r->evidence[i].weight;
    float average = total_weight / r->evidence_count;
    if (average >= r->induction_threshold) {
        char conclusion[128];
        snprintf(conclusion, 127, "Induced from %d evidence (avg: %.2f)", r->evidence_count, average);
        reasoning_add_adv_conclusion(r, conclusion, REASONING_INDUCTIVE, average);
        r->successful_reasonings++;
    }
    r->total_reasonings++;
    return 0;
}

int reasoning_abduce(ReasoningState* r) {
    if (!r || r->adv_conclusion_count == 0) return -1;
    r->current_reasoning_mode = REASONING_ABDUCTIVE;
    float best_certainty = 0.0f;
    int best_idx = -1;
    for (int i = 0; i < r->adv_conclusion_count; i++) {
        if (r->adv_conclusions[i].certainty > best_certainty) {
            best_certainty = r->adv_conclusions[i].certainty;
            best_idx = i;
        }
    }
    if (best_idx >= 0) {
        char explanation[128];
        snprintf(explanation, 127, "Best explanation: %s", r->adv_conclusions[best_idx].statement);
        reasoning_add_adv_conclusion(r, explanation, REASONING_ABDUCTIVE, best_certainty * 0.8f);
        r->successful_reasonings++;
    }
    r->total_reasonings++;
    return 0;
}

int reasoning_analogize(ReasoningState* r, int from_hypothesis) {
    if (!r || from_hypothesis < 0 || from_hypothesis >= r->hypothesis_count) return -1;
    r->current_reasoning_mode = REASONING_ANALOGICAL;
    ReasoningHypothesis* from = &r->hypotheses[from_hypothesis];
    char conclusion[128];
    snprintf(conclusion, 127, "Analogous to: %s", from->claim);
    reasoning_add_adv_conclusion(r, conclusion, REASONING_ANALOGICAL, from->confidence * 0.7f);
    r->successful_reasonings++;
    r->total_reasonings++;
    return 0;
}

int reasoning_infer_causal(ReasoningState* r, int cause_idx, int effect_idx) {
    if (!r || cause_idx < 0 || cause_idx >= r->hypothesis_count ||
        effect_idx < 0 || effect_idx >= r->hypothesis_count) return -1;
    r->current_reasoning_mode = REASONING_CAUSAL;
    char conclusion[128];
    snprintf(conclusion, 127, "Cause: %s -> Effect: %s",
             r->hypotheses[cause_idx].claim, r->hypotheses[effect_idx].claim);
    reasoning_add_adv_conclusion(r, conclusion, REASONING_CAUSAL,
                                 (r->hypotheses[cause_idx].confidence + r->hypotheses[effect_idx].confidence) / 2.0f);
    r->successful_reasonings++;
    r->total_reasonings++;
    return 0;
}

void reasoning_think(ReasoningState* r, const char* thought) {
    if (!r || !thought || r->thought_count >= MAX_THOUGHTS) return;
    strncpy(r->thoughts[r->thought_count], thought, 127);
    r->thoughts[r->thought_count][127] = '\0';
    r->thought_count++;
    r->current_thought = r->thought_count - 1;
}

const char* reasoning_get(ReasoningState* r) {
    if (!r || r->thought_count == 0) return NULL;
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
