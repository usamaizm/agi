#ifndef COGNITION_H
#define COGNITION_H

/*
 * cognition.h — the thinking-system state and cycle.
 *
 * Holds percepts, concepts, relations, hypotheses, and plans
 * (bounded: 128 concepts, 96 relations, 32 hypotheses) plus the
 * attention, working-memory, episodic-record, counterfactual, and
 * curiosity passes that cognition_perceive() runs over them. This
 * is the pre-upgrade cognition; the rebuild plan is
 * docs/COGNITION_UPGRADE.md.
 */

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <time.h>
#include "memory_safety.h"
#include "module.h"
#include "permission_manager.h"
#include "action_gateway.h"
#include "observation.h"
#include "port.h"


#define MAX_CONCEPTS 128
#define MAX_RELATIONS 96
#define MAX_HYPOS 32
#ifndef MAX_PLANS
#define MAX_PLANS 16
#endif
#define MAX_BEHAVIORS 32

/* Milestone D (DQ3): a causal relation below this strength is not
 * eligible to predict. A scored incorrect outcome can drive a
 * relation to 0.0, at which point it stops predicting until a
 * scored outcome lifts it back. */
#define COGNITION_PREDICTION_FLOOR 0.1f
#define COGNITION_AGENCY_TIMER_MAGIC 0x4147454Eu

typedef enum {
    PERCEPT_OBJECT,
    PERCEPT_EVENT,
    PERCEPT_RELATION,
    PERCEPT_SELF
} PerceptType;

typedef struct {
    char name[32];
    PerceptType type;
    float activation;
    long last_observed;
} Concept;

typedef struct {
    char from[24];
    char to[24];
    float strength;
    char type[12];
    int observed;
} Relation;

typedef struct {
    char hypothesis[64];
    float confidence;
    int supporting;
    int contradicting;
    long created;
    int tested;
} Hypothesis;

typedef struct {
    char goal_text[64];
    float priority;
    int active;
    long created;
    int status; /* 0 pending, 1 active, 2 completed, 3 failed, 4 rejected */
} CognGoal;

typedef struct {
    char step_text[48];
    float value;
} CognStep;

typedef struct {
    CognStep steps[6];
    int step_count;
    float expected_value;
    long created;
    int current_step;
    int status; /* 0 none, 1 active, 2 completed, 3 failed, 4 cancelled */
} CognPlan;

typedef struct {
    char action[32];
    float utility;
    int times_used;
    int times_succeeded;
} Behavior;

#define COG_AGENCY_DECISION_HISTORY 16
typedef enum {
    COG_AGENCY_DELIBERATION_NONE = 0,
    COG_AGENCY_DELIBERATION_SELECTED = 1,
    COG_AGENCY_DELIBERATION_NO_CANDIDATE = 2,
    COG_AGENCY_DELIBERATION_LOW_CONFIDENCE = 3
} CognAgencyDeliberationReason;
typedef struct {
    int selected_index;
    int runner_up_index;
    int candidate_count;
    float selected_score;
    float runner_up_score;
    float confidence_margin;
    int reason;
} CognAgencyDeliberation;

typedef enum {
    COG_AGENCY_REVIEW_NONE = 0,
    COG_AGENCY_REVIEW_CONTINUE = 1,
    COG_AGENCY_REVIEW_REVISE = 2,
    COG_AGENCY_REVIEW_ABANDON = 3,
    COG_AGENCY_REVIEW_INSUFFICIENT_EVIDENCE = 4
} CognAgencyReviewDecision;
typedef struct {
    int goal_index;
    int decision;
    int supporting_evidence;
    int contradicting_evidence;
    float evidence_score;
    float revised_priority;
} CognAgencyGoalReview;

typedef enum {
    COG_AGENCY_DECISION_NONE = 0,
    COG_AGENCY_DECISION_ACT = 1,
    COG_AGENCY_DECISION_ABSTAIN = 2
} CognAgencyDecisionKind;
typedef enum {
    COG_AGENCY_REASON_NONE = 0,
    COG_AGENCY_REASON_GOAL_STEP = 1,
    COG_AGENCY_REASON_PAUSED = 2,
    COG_AGENCY_REASON_DISABLED = 3,
    COG_AGENCY_REASON_NO_BUDGET = 4,
    COG_AGENCY_REASON_NO_GOAL = 5,
    COG_AGENCY_REASON_INSUFFICIENT_BUDGET = 6,
    COG_AGENCY_REASON_INVALID_PLAN = 7,
    COG_AGENCY_REASON_EVIDENCE_FAILED = 8,
    COG_AGENCY_REASON_POLICY_DENIED = 9
} CognAgencyDecisionReason;
typedef enum {
    COG_AGENCY_OUTCOME_NONE = 0,
    COG_AGENCY_OUTCOME_SUCCEEDED = 1,
    COG_AGENCY_OUTCOME_FAILED = 2,
    COG_AGENCY_OUTCOME_ABSTAINED = 3
} CognAgencyOutcome;
typedef struct {
    int kind;
    int reason;
    int outcome;
    int goal_index;
    int step_index;
    int budget_before;
    int budget_after;
    uint64_t sequence;
    int64_t cycle;
    float goal_priority;
    char action[64];
    char rationale[96];
} CognAgencyDecision;

typedef struct {
    Concept concepts[MAX_CONCEPTS];
    int concept_count;

    Relation relations[MAX_RELATIONS];
    int relation_count;

    Hypothesis hypotheses[MAX_HYPOS];
    int hypo_count;

    CognGoal goals[MAX_PLANS];
    int goal_count;

    CognPlan plans[MAX_PLANS];
    int plan_count;

    Behavior behaviors[MAX_BEHAVIORS];
    int behavior_count;

    float curiosity_level;
    float learning_rate;
    long last_update;

    char last_observation[64];
    char last_prediction[64];
    float prediction_accuracy; /* -1 until an explicit outcome is scored */
    int predictions_scored;
    int predictions_correct;
    bool prediction_pending;

    int cycles;
    int perceptions;
    int agency_enabled;
    int agency_paused;
    int agency_budget;
    int agency_actions;
    CognAgencyDecision agency_decisions[COG_AGENCY_DECISION_HISTORY];
    int agency_decision_count;
    int agency_decision_next;
    uint64_t agency_decision_sequence;
    /* Runtime-only gateway counters; policy state is initialized from the
     * built-in exact-resource allowlist and is never loaded from snapshots. */
    uint64_t agency_gateway_executed;
    uint64_t agency_gateway_denied;
    bool observation_pending;
    float appreciation;

    long profile_perceive_us;
    long profile_learn_us;
    long profile_wm_us;
    long profile_episodic_us;
    long profile_curiosity_us;
    long profile_reason_us;
    long profile_counterfactual_us;
    long profile_goal_us;
    long profile_plan_us;
    long profile_act_us;
    long profile_total_us;
} Cognition;

Cognition* cognition_module_state(void);
Module* cognition_module(void);

void cognition_init(void* state);
void cognition_run(void* state);
void cognition_perceive(Cognition* c, const char* input);
/* Milestone B: typed sensor observations (docs/PROTOCOLS.md §10).
 * cognition_handle_message is the real message handler installed by
 * the harness; cognition_perceive_observation is the typed entry it
 * calls. Neither renders a sensor value as text for perception (the
 * text firewall); the canonical trace string is bookkeeping only.
 * cognition_observation_dropped reports how many observations were
 * skipped as seq gaps for a source (-1 when the source is unknown). */
int cognition_handle_message(const Message* msg);
void cognition_perceive_observation(Cognition* c, const Observation* obs);
int cognition_observation_dropped(const char* source);
/* Typed text utterances (io -> cognition): count of TextObservation
 * payloads the handler accepted and perceived, process-lifetime.
 * The harness compares it before/after a send to verify exactly-once
 * delivery; it never decreases and is not persisted. */
long cognition_text_observations_accepted(void);
void cognition_learn(Cognition* c);
void cognition_reason(Cognition* c);
void cognition_goal(Cognition* c);
/* Compare grounded goal proposals without mutating cognition. */
int cognition_agency_deliberate(const Cognition* c, CognAgencyDeliberation* result);
void cognition_plan(Cognition* c);
void cognition_act(Cognition* c);
void cognition_cycle(Cognition* c);
/* Bounded internal agency: each tick performs at most one read-only
 * knowledge action. New evidence replenishes a finite action budget.
 * Outcomes are recorded internally only after the operation succeeds. */
bool cognition_agency_action_is_allowlisted(PermissionAction permission,
                                         const char* action,
                                         const char* resource);
/* Production reader for the gateway denial ledger: per-reason count
 * and last reason for the cognition agency gateway (0 / NONE before
 * initialization). Allowlist pre-denials are recorded with
 * ACTION_GATEWAY_DENIAL_ALLOWLIST, so counts sum to total denials. */
uint64_t cognition_agency_denial_count(ActionGatewayDenialReason reason);
ActionGatewayDenialReason cognition_agency_last_denial_reason(void);
/* Lane AA: one read-only agency health report. Counts are exact over
 * the retained decision ring (not lifetime totals beyond it);
 * abstention_rate_milli is -1 when no decision is retained, never a
 * fabricated 0. denial_total sums every ledger reason. Invalid or
 * out-of-range state returns -1 and leaves *report untouched. */
typedef struct {
    int enabled;
    int paused;
    int budget;
    int actions;
    int goals_pending;
    int goals_active;
    int goals_completed;
    int goals_failed;
    int goals_rejected;
    int plans_active;
    int decisions_retained;
    int decisions_act;
    int decisions_abstain;
    int outcomes_succeeded;
    int outcomes_failed;
    int abstention_rate_milli;
    uint64_t gateway_executed;
    uint64_t gateway_denied;
    uint64_t denial_total;
    ActionGatewayDenialReason last_denial_reason;
} CognAgencyReport;
int cognition_agency_report(const Cognition* c, CognAgencyReport* report);
int cognition_agency_tick(Cognition* c);
/* Propose a goal from existing cognition/graph state without replenishing
 * the finite action budget. Requires at least two remaining credits. */
int cognition_agency_propose_goal(Cognition* c, const char* concept, float priority);
int cognition_agency_reprioritize_goal(Cognition* c, int goal_index, float priority);
int cognition_agency_reject_goal(Cognition* c, int goal_index);
/* Review an active goal against current concepts, relations, and scored hypotheses.
 * Review is read-only; apply is a separate explicit state transition. */
int cognition_agency_review_goal(const Cognition* c, int goal_index, CognAgencyGoalReview* review);
int cognition_agency_apply_goal_review(Cognition* c, const CognAgencyGoalReview* review);
int cognition_agency_enable(Cognition* c, int action_budget);
void cognition_agency_disable(Cognition* c);

float cognition_get_appreciation(Cognition* c);
void cognition_handle_user_feedback(Cognition* c, const char* input);
const char* cognition_appreciation_message(Cognition* c);

const char* cognition_get_goal(Cognition* c);
const char* cognition_get_prediction(Cognition* c);
float cognition_get_accuracy(Cognition* c);
void cognition_record_prediction_outcome(Cognition* c, const char* prediction,
                                         bool occurred);
/* Milestone D: the terminal outcome router (design §4.7). Scores a
 * pending prediction from the user's input and applies the
 * credit-assignment rules. Returns 1 when an outcome was scored, 0
 * when no outcome was scored, -1 on invalid arguments. Deterministic.
 * cognition_outcome_failures counts post-score steps that failed
 * (counted, never fatal, never rolls back the score). */
int cognition_process_outcome(Cognition* c, const char* input);
/* Milestone D5: the reactor outcome entry. Scores a pending
 * prediction against a typed observation: an exact match between
 * obs->source and the pending consequent counts as occurred and
 * applies the same credit-assignment steps as the terminal router.
 * The trace string is never parsed (text firewall). A non-matching
 * source is not an outcome and leaves the prediction pending: a
 * sensor reading cannot express negation, and the measured value
 * is not evaluated, so reactor mode never scores a prediction
 * incorrect from absence or magnitude alone. Returns 1 when an
 * outcome was scored, 0 when no outcome was scored (no pending
 * prediction, non-matching source, an expired prediction, or a
 * missing relation), -1 on invalid arguments.
 * cognition_perceive_observation calls this before perceiving the
 * observation, so scoring precedes the next cognition_act. */
int cognition_score_observation_outcome(Cognition* c, const Observation* obs);
long cognition_outcome_failures(void);

void cognition_process_with_attention(Cognition* c, const char* input);
void cognition_update_working_memory(Cognition* c);
/* Current focus-of-attention workspace (capacity 4), read-only.
 * Count is 0 before the first working-memory update; name is NULL
 * out of range. See docs/COGNITION_FOCUS.md. */
int cognition_focus_count(void);
const char* cognition_focus_name(int index);
void cognition_record_episodic(Cognition* c, const char* event, float significance);
void cognition_generate_counterfactuals(Cognition* c);
void cognition_drive_curiosity(Cognition* c);

int cognition_wm_count(Cognition* c);
int cognition_episodic_count(Cognition* c);
int cognition_counterfactual_count(Cognition* c);

/* Milestone C: queue a knowledge query for the next even-cycle reason
 * step (0 ok, -1 on full/invalid input). The ask: variant marks the
 * query so the reason step prints its answer. */
int cognition_queue_knowledge_query(const char* subject, const char* predicate, const char* object);
int cognition_queue_knowledge_query_for_ask(const char* subject, const char* predicate, const char* object);
/* Multi-hop caller accounting: chain consults attempted when the
 * direct consult did not verify, and how many found a chain vs
 * abstained. Process-lifetime counters. */
long cognition_chain_consult_attempts(void);
long cognition_chain_consult_found(void);
long cognition_chain_consult_abstained(void);
/* Deliberation (test-time compute) accounting for the chain-consult
 * batch: hop units allocated/spent under the per-drain budget, and
 * queries that abstained because the budget allocated them zero
 * hops (counted, never dropped). */
long cognition_deliberation_allocated(void);
long cognition_deliberation_spent(void);
long cognition_deliberation_zero_abstained(void);
/* Causal query caller: cognition records bounded binary samples
 * (observation vs intervention kept distinct) and answers
 * cause->effect queries through causal discovery. Every discovered
 * edge is PROPOSED only; insufficient support or no edge is an
 * honest abstention, never a verified claim and never promoted. */
typedef struct {
    int proposed;   /* 1 if a PROPOSED edge cause->effect was found */
    int directed;   /* 1 if oriented cause->effect */
    int abstained;  /* 1 if no verdict (counted) */
    int effect_permille;
    long support;
} CognitionCausalAnswer;
int cognition_causal_record(const char* const* names, int name_count,
                            unsigned mask, int intervened_index);
int cognition_causal_query(const char* cause, const char* effect,
                           CognitionCausalAnswer* out);
long cognition_causal_queries(void);
long cognition_causal_proposed(void);
long cognition_causal_abstained(void);
/* Milestone C: import a verified reasoning conclusion as a cognition
 * hypothesis, keeping the conclusion's certainty and the reasoning
 * hypothesis's supporting/contradicting counts. Unlike the private
 * add_hypothesis path, this does NOT reset confidence to 0.5. Acts
 * on the cognition module state. */
void cognition_import_reasoning_conclusion(const char* claim, float certainty, int supporting, int contradicting);
float cognition_curiosity_drive(Cognition* c);
float cognition_attention_span(Cognition* c);
int cognition_episodic_recall(Cognition* c, const char* query, char* out, int out_size);

#endif
