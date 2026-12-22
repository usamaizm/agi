#ifndef REASONING_H
#define REASONING_H

#include "module.h"
#include "port.h"
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <time.h>

#define MAX_THOUGHTS 64
#define MAX_CONCLUSIONS 32
#define MAX_INFERENCES 32 /* bounded inference capacity */
#define MAX_CHAINS 8

typedef enum {
    REASONING_DEDUCTIVE = 1,
    REASONING_INDUCTIVE = 2,
    REASONING_ABDUCTIVE = 3,
    REASONING_ANALOGICAL = 4,
    REASONING_CAUSAL = 5
} AdvancedReasoningType;

typedef struct ReasoningHypothesis {
    char claim[64];
    float confidence;
    int support_count;
    int contradiction_count;
    time_t created_at;
    bool verified;
} ReasoningHypothesis;

typedef struct {
    char statement[128];
    AdvancedReasoningType type;
    float certainty;
    ReasoningHypothesis* source_hypothesis;
    time_t timestamp;
} AdvancedConclusion;

typedef struct {
    char description[64];
    float weight;
    time_t timestamp;
    bool used;
    int hypothesis_index; /* -1 means unscoped; cannot verify a hypothesis */
    int supports;         /* 1 supports, -1 contradicts, 0 unclassified */
} Evidence;
#define MAX_HYPOTHESES 16
#define MAX_ADVANCED_CONCLUSIONS 8
#define MAX_EVIDENCE 32

/* Strategy tracking (folded in from the former meta_reasoning module,
 * 2026-12-05 consolidation): which reasoning mode works best, learned
 * from conclusion confidence over time. */
#define MAX_STRATEGIES 8

typedef struct {
    char name[32];
    float effectiveness;
    int use_count;
    time_t last_used;
} ReasoningStrategy;

typedef struct {
    char premise[64];
    char conclusion[64];
    float confidence;
    time_t timestamp;
} Inference;

typedef struct {
    char conclusion[64];
    float confidence;
    int source_inference;
    time_t timestamp;
} Conclusion;

typedef struct {
    char chain[32][64];
    int length;
    float strength;
} InferenceChain;

typedef struct {
    char thoughts[MAX_THOUGHTS][128];
    int thought_count;
    int current_thought;
    int inference_count;
    Inference inferences[MAX_INFERENCES];
    int conclusion_count;
    Conclusion conclusions[MAX_CONCLUSIONS];
    int chain_count;
    InferenceChain chains[MAX_CHAINS];
    float reasoning_depth;
    float logic_confidence;

    ReasoningHypothesis hypotheses[MAX_HYPOTHESES];
    int hypothesis_count;
    int active_hypothesis;
    AdvancedConclusion adv_conclusions[MAX_ADVANCED_CONCLUSIONS];
    int adv_conclusion_count;
    Evidence evidence[MAX_EVIDENCE];
    int evidence_count;
    AdvancedReasoningType current_reasoning_mode;
    float deduction_threshold;
    float induction_threshold;
    int total_reasonings;
    int successful_reasonings;

    /* Strategy tracking (former meta_reasoning state). */
    ReasoningStrategy strategies[MAX_STRATEGIES];
    int strategy_count;
    int active_strategy;
    float meta_confidence;
    time_t last_evaluation;
} ReasoningState;

void reasoning_init(void* state);
void reasoning_run(void* state);
void reasoning_cleanup(void* state);

void reasoning_think(ReasoningState* r, const char* thought);
const char* reasoning_get(ReasoningState* r);
void reasoning_infer(ReasoningState* r, const char* premise, const char* conclusion, float confidence);
void reasoning_draw_conclusions(ReasoningState* r);
void reasoning_build_chain(ReasoningState* r);

/* Bounded retention (finding 9): the hypothesis, evidence, and
 * advanced-conclusion arrays are fixed-size working history. The adds
 * below evict the OLDEST entry when full instead of failing, so a
 * long consult session never fails for capacity; evidence of an
 * evicted hypothesis becomes unscoped and conclusion pointers to it
 * are cleared. Callers must not assume an old index or pointer stays
 * valid after further adds. */
int reasoning_add_hypothesis(ReasoningState* r, const char* claim, float confidence);
int reasoning_add_evidence(ReasoningState* r, const char* description, float weight);
int reasoning_add_evidence_for_hypothesis(ReasoningState* r, int hypothesis_index,
                                          const char* description, float weight,
                                          bool supports);
int reasoning_add_adv_conclusion(ReasoningState* r, const char* statement, AdvancedReasoningType type, float certainty);
int reasoning_verify_hypothesis(ReasoningState* r, int hypothesis_index);

/* Milestone C: consult the canonical assertion store about one claim.
 * Reads the store; writes only reasoning state. Returns 0 when the
 * consult was performed (even when the claim is not verified) and -1
 * on bad input or a NULL state. */
typedef struct {
    int verified;              /* 1 if reasoning_verify_hypothesis returned 0 */
    int conclusion_index;      /* index into adv_conclusions, or -1 */
    uint64_t premise_ids[8];   /* ids of the supporting assertions used */
    int premise_count;
    float support, contradiction;
} ReasoningAnswer;
int reasoning_consult_query(ReasoningState* r, const char* subject,
                            const char* predicate, const char* object,
                            ReasoningAnswer* out);

/* Multi-hop consult: shortest chain subject -> ... -> object over
 * ACCEPTED assertions only, for the transitive predicates is_a and
 * causes (the same pair inference_transitive_closure closes; every
 * other predicate abstains rather than assuming transitivity).
 * PROPOSED/DISPUTED/RETRACTED assertions are never hops, and a hop
 * with a disputed exact twin or an accepted/disputed negated twin
 * is unusable. Nothing is promoted or written to the store.
 * Strength is the product of hop confidences x 0.9^(hops-1) (the
 * transitive-closure factor), recorded as ONE chain evidence item,
 * never summed as independent corroboration. Verified only when
 * strength meets the deduction threshold. When no complete chain
 * exists within max_hops (1..8), the consult abstains: found=0,
 * abstained=1, reasoning state untouched. Provenance is the ordered
 * premise_ids and node names of the chain actually used.
 * Returns 0 when the consult was performed (found or abstained),
 * -1 on bad input. Production caller: cognition's knowledge-query
 * drain, when the direct consult does not verify. */
#define REASONING_CHAIN_MAX_HOPS 8
typedef struct {
    int found;                 /* 1 if a complete chain was used */
    int abstained;             /* 1 if no complete chain / non-transitive */
    int verified;              /* 1 if strength met the threshold */
    int conclusion_index;      /* index into adv_conclusions, or -1 */
    int hop_count;
    uint64_t premise_ids[REASONING_CHAIN_MAX_HOPS];
    char nodes[REASONING_CHAIN_MAX_HOPS + 1][64];
    float strength;
} ReasoningChainAnswer;
int reasoning_consult_chain(ReasoningState* r, const char* subject,
                            const char* predicate, const char* object,
                            int max_hops, ReasoningChainAnswer* out);
int reasoning_deduct(ReasoningState* r, int hypothesis_index);
int reasoning_induce(ReasoningState* r);
int reasoning_abduce(ReasoningState* r);
int reasoning_analogize(ReasoningState* r, int from_hypothesis);
int reasoning_infer_causal(ReasoningState* r, int cause_idx, int effect_idx);

/* Binary MSG_NOTIFY payload for reasoning_handle_message. Text
 * field is NUL-terminated and zero-padded. */
typedef struct {
    char claim[64];
    float confidence; /* finite, 0..1 */
} ReasoningHypothesisMsg;

/* Real handler (dummy-handler tranche 5): MSG_NOTIFY with an exact
 * ReasoningHypothesisMsg records a producer-reported hypothesis,
 * unverified, at its producer-reported confidence. Nothing is
 * verified, accepted, or promoted by message. Any other type/size,
 * malformed text field, non-finite/out-of-range confidence, or a
 * full hypothesis table is rejected (-1) with state untouched (no
 * silent eviction through the message path). */
int reasoning_handle_message(const Message* msg);

ReasoningState* reasoning_module_state(void);
Module* reasoning_module(void);

#endif
