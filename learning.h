#ifndef LEARNING_H
#define LEARNING_H

#include <stdbool.h>
#include <stddef.h>
#include "module.h"
#include "port.h"
#include "cognition.h"
#include <stdint.h>
#include <time.h>

#define MAX_EXPERIENCES 64
#define MAX_PATTERNS 32
#define MAX_SKILLS 16

typedef struct {
    float input[8];
    float output[4];
    float reward;
    time_t timestamp;
    int usage_count;
} Experience;

typedef struct {
    float weights[8];
    float bias;
    float accuracy; /* In-sample running correctness; not held-out accuracy. */
    int sample_count;
    bool active;
} LearningPattern;

/* Caller-owned complete pattern snapshot; restore is explicit and local. */
typedef struct {
    float weights[8];
    float bias;
    float accuracy;
    int sample_count;
    int pattern_index;
    bool valid;
} LearningCheckpoint;

typedef struct {
    char name[24];
    float proficiency;
    int usage_count;
    time_t last_practiced;
    bool learned;
    /* Milestone D (D2): the learning_run tick at which this skill
     * was last practiced (or acquired). learning_run decays a skill
     * that was not practiced since the last tick. */
    int last_practice_tick;
} Skill;

typedef struct {
    Experience experiences[MAX_EXPERIENCES];
    int exp_count;
    int exp_index;

    LearningPattern patterns[MAX_PATTERNS];
    int pattern_count;

    Skill skills[MAX_SKILLS];
    int skill_count;

    float learning_rate;
    float decay_rate;
    float reinforcement_strength;
    int total_learnings;
    int successful_learnings;
    float overall_accuracy; /* Legacy fraction of rewards > 0.5; not task accuracy. */
    /* Milestone D (D2): the number of learning_run ticks completed.
     * Skill decay is keyed to this counter, not to wall time. */
    int run_ticks;
} LearningState;

void learning_init(void* state);
void learning_run(void* state);
void learning_cleanup(void* state);

int learning_add_experience(LearningState* l, float* input, float* output, float reward);
int learning_recall(LearningState* l, float* input, float* output);
int learning_recall_best(LearningState* l, float* input, float* output);

int learning_add_pattern(LearningState* l, float* weights, float bias);
int learning_recognize_pattern(LearningState* l, float* input);
/* Explicit supervised update of one bounded binary linear pattern. */
int learning_train_pattern(LearningState* l, int pattern_index,
                           const float input[8], float target,
                           float learning_rate);
int learning_pattern_predict(const LearningState* l, int pattern_index,
                             const float input[8], float* probability);
int learning_checkpoint_pattern(const LearningState* l, int pattern_index,
                                LearningCheckpoint* checkpoint);
int learning_restore_pattern(LearningState* l,
                             const LearningCheckpoint* checkpoint);

/* Milestone D (D2): encode a scored prediction outcome as a
 * learning experience (input[8], output[4]). input[0] is the
 * relation strength BEFORE the update (the strength that produced
 * the prediction); output[1] is the strength AFTER it. The other
 * inputs are the from/to concept activations, the scored fraction,
 * the prediction accuracy (0.5 when unmeasured), appreciation,
 * the normalised cycle count, and a reserved 0.0. Returns 0 on
 * success, -1 on invalid arguments with no state change. */
int learning_encode_scored_outcome(const Cognition* c, const char* from, const char* to,
                                   float strength_before, float strength_after,
                                   bool occurred, float* input, float* output);

/* Milestone D (D2): adapt the learning rate from the scored-outcome
 * utility ratio (correct/scored). This is the counter_factual
 * learning-rate rule, relocated: learning_rate += utility_ratio *
 * 0.02, clamped to [0.01, 0.5], so it moves at most 0.02 per
 * outcome. A non-finite or out-of-[0,1] ratio returns -1 with no
 * change. Only LearningState.learning_rate adapts; the Cognition
 * learning_rate is a different quantity and stays fixed. */
int learning_adapt_rate(LearningState* l, float utility_ratio);

int learning_acquire_skill(LearningState* l, const char* name);
/* Records practice only; mastery requires separately validated feedback. */
int learning_practice_skill(LearningState* l, const char* name);
/* Milestone D (D2): record a practice backed by a scored successful
 * outcome -- the separately validated feedback that
 * learning_practice_skill's contract refers to. Proficiency grows
 * learning_rate * (1 - proficiency) per scored success and the skill
 * counts as learned above 0.8. Bare practice records only and never
 * grows proficiency (merged #125 rule, pinned by
 * test_learning_control). The outcome router calls this, never
 * learning_practice_skill. */
int learning_record_scored_practice(LearningState* l, const char* name);
float learning_get_skill_proficiency(LearningState* l, const char* name);

/* Milestone D (D4): explicit forgetting, human-invoked only (the
 * REPL `unlearn` command). learning_forget_skill removes the named
 * skill and compacts the table, preserving the order of the rest;
 * a learned skill (proficiency > 0.8) is forgettable only this way,
 * never by a tick. learning_forget_pattern deactivates the pattern
 * at pattern_index: recognition, prediction, training, checkpoint
 * and restore already refuse inactive patterns, and the slot is
 * retained (indices of other patterns, and any outstanding
 * checkpoint, stay meaningful) rather than recycled. Neither path
 * touches the learning counters (total_learnings,
 * successful_learnings, run_ticks): counters are the measurement
 * and are never forgotten. Neither path references the knowledge
 * graph: canonical assertions are outside D's forget scope.
 * Returns 0 on success, -1 on invalid arguments or a missing
 * skill/pattern with no state change. */
int learning_forget_skill(LearningState* l, const char* name);
int learning_forget_pattern(LearningState* l, int pattern_index);

/* Binary MSG_NOTIFY payload: a totals-only assertion against
 * the live learning module state. Every field must match
 * current state exactly; a report claiming different totals
 * (for example a learned skill or a successful learning that
 * no scored outcome produced) rejects untouched, and
 * validating a report never applies skill decay. Experiences,
 * patterns, and skills change only through the explicit
 * learning_* paths. */
typedef struct {
    int64_t exp_count;
    int64_t exp_index;
    int64_t pattern_count;
    int64_t active_pattern_count;
    int64_t skill_count;
    int64_t learned_skill_count;
    int64_t total_learnings;
    int64_t successful_learnings;
    int64_t run_ticks;
    float learning_rate;
    float decay_rate;
    float reinforcement_strength;
    float overall_accuracy;
} LearningReportMsg;

/* Real handler (dummy-handler tranche 44): MSG_NOTIFY
 * LearningReportMsg validates the producer-reported totals.
 * Unknown types and malformed payloads reject (-1) with
 * state untouched. */
int learning_handle_message(const Message* msg);

/* Handler deepening tranche 2: MSG_REQUEST command envelope.
 * ACQUIRE/PRACTICE invoke the explicit skill paths (practice is
 * recorded, never treated as mastery evidence); QUERY_SKILL
 * replies with measured proficiency and usage count. No command
 * records a scored outcome or marks a skill learned.
 * Remote-origin commands reject; MSG_NOTIFY report-sync retained. */
typedef enum { LEARNING_COMMAND_ACQUIRE_SKILL = 1, LEARNING_COMMAND_PRACTICE_SKILL,
               LEARNING_COMMAND_QUERY_SKILL } LearningCommand;
typedef struct {
    int command;
    char name[24];
} LearningCommandMsg;
typedef struct {
    int command;
    int result;        /* 1 = skill present, 0 = absent */
    int64_t value;     /* usage_count */
    float value_f;     /* proficiency */
    char text[64];
} LearningCommandReplyMsg;

LearningState* learning_module_state(void);
Module* learning_module(void);

#endif
