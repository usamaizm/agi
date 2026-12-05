#ifndef ADVANCED_REASONING_H
#define ADVANCED_REASONING_H

#include <stdbool.h>
#include <stddef.h>
#include "module.h"
#include "reasoning.h"

#define MAX_HYPOTHESES 16
#define MAX_ADVANCED_CONCLUSIONS 8
#define MAX_EVIDENCE 32

typedef struct {
    char claim[64];
    float confidence;
    int support_count;
    int contradiction_count;
    long created_at;
    bool verified;
} ARHypothesis;

typedef struct {
    char statement[128];
    AdvancedReasoningType type;
    float certainty;
    ARHypothesis* source_hypothesis;
    long timestamp;
} ARAdvancedConclusion;

typedef struct {
    char description[64];
    float weight;
    long timestamp;
    bool used;
} AREvidence;

typedef struct {
    ARHypothesis hypotheses[MAX_HYPOTHESES];
    int hypothesis_count;
    int active_hypothesis;

    ARAdvancedConclusion conclusions[MAX_ADVANCED_CONCLUSIONS];
    int conclusion_count;

    AREvidence evidence[MAX_EVIDENCE];
    int evidence_count;

    AdvancedReasoningType current_reasoning_mode;
    float deduction_threshold;
    float induction_threshold;
    int total_reasonings;
    int successful_reasonings;
} AdvancedReasoningState;

void advanced_reasoning_init(void* state);
void advanced_reasoning_run(void* state);
void advanced_reasoning_cleanup(void* state);

int advanced_reasoning_add_hypothesis(AdvancedReasoningState* r, const char* claim, float confidence);
int advanced_reasoning_add_evidence(AdvancedReasoningState* r, const char* description, float weight);
int advanced_reasoning_add_conclusion(AdvancedReasoningState* r, const char* statement, AdvancedReasoningType type, float certainty);
int advanced_reasoning_verify_hypothesis(AdvancedReasoningState* r, int hypothesis_index);
int advanced_reasoning_deduct(AdvancedReasoningState* r, int hypothesis_index);
int advanced_reasoning_induce(AdvancedReasoningState* r);
int advanced_reasoning_abduce(AdvancedReasoningState* r);
int advanced_reasoning_analogize(AdvancedReasoningState* r, int from_hypothesis);
int advanced_reasoning_infer_causal(AdvancedReasoningState* r, int cause_idx, int effect_idx);

AdvancedReasoningState* advanced_reasoning_module_state(void);
Module* advanced_reasoning_module(void);

#endif