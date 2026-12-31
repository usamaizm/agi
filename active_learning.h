#ifndef ACTIVE_LEARNING_H
#define ACTIVE_LEARNING_H

#include <stdint.h>
#include "module.h"
#include "port.h"

/*
 * active_learning — curiosity-driven acquisition ranking.
 *
 * The existing curiosity module owns the exploration drive and a
 * UCB policy over words; it does not decide WHICH uncertain claim
 * is worth testing next. This module is that decision layer and
 * nothing more: it ranks candidate claims (subject/predicate/
 * object triples with a current belief probability) by expected
 * information gain per unit cost, selects the best affordable
 * candidate or abstains (counted), and folds scored outcomes back
 * into the belief by Bayes' rule. Realized information gain from
 * a scored outcome is reported to curiosity through
 * curiosity_record_outcome — the only path by which a scalar
 * reward may reach the UCB policy (Milestone D, DQ2).
 *
 * Epistemic boundary: candidates seeded from the knowledge graph
 * come only from PROPOSED or DISPUTED assertions — claims not yet
 * accepted are exactly the ones worth testing. Nothing here
 * accepts, promotes, or writes knowledge; outcomes update local
 * belief only. Promotion remains gated on the free-being ruling.
 */

#define ACTIVE_LEARNING_MAX_CANDIDATES 64
#define ACTIVE_LEARNING_SUBJECT_MAX 64
#define ACTIVE_LEARNING_PREDICATE_MAX 32
#define ACTIVE_LEARNING_OBJECT_MAX 64

/* A candidate whose posterior leaves this band is resolved: the
 * claim is settled enough that further testing buys ~no gain. */
#define ACTIVE_LEARNING_RESOLVE_HIGH 0.95f
#define ACTIVE_LEARNING_RESOLVE_LOW 0.05f

typedef enum {
    ACTIVE_LEARNING_OPEN = 0,     /* available for selection */
    ACTIVE_LEARNING_SELECTED,     /* chosen, outcome outstanding */
    ACTIVE_LEARNING_RESOLVED      /* posterior outside the band */
} ActiveLearningStatus;

typedef struct {
    int id;                       /* stable, monotonic, never reused */
    char subject[ACTIVE_LEARNING_SUBJECT_MAX];
    char predicate[ACTIVE_LEARNING_PREDICATE_MAX];
    char object[ACTIVE_LEARNING_OBJECT_MAX];
    float belief;                 /* current P(claim true), in (0,1) */
    float value;                  /* caller-assessed worth, (0,10] */
    float cost;                   /* caller-assessed cost, [0,1000] */
    int trials;                   /* scored outcomes folded in */
    int successes;                /* outcomes observed true */
    uint64_t assertion_id;        /* KG assertion seeded from, 0 = none */
    ActiveLearningStatus status;
    float last_realized_gain;     /* bits, from the latest outcome */
} ActiveLearningCandidate;

typedef struct {
    ActiveLearningCandidate candidates[ACTIVE_LEARNING_MAX_CANDIDATES];
    int candidate_count;
    int next_id;
    int selections;               /* select_next picks made */
    int abstentions;              /* select_next calls that abstained */
    int outcomes;                 /* scored outcomes recorded */
    double total_realized_gain;   /* bits, summed over outcomes */
    int last_selected_id;         /* 0 = none yet */
} ActiveLearningState;

void active_learning_init(void* state);
void active_learning_run(void* state);
void active_learning_cleanup(void* state);

/* Binary entropy of a belief, in bits: H(0.5)=1, H(0)=H(1)=0.
 * Returns -1 for a non-finite or out-of-[0,1] input. */
float active_learning_entropy(float belief);

/* Acquisition score: value * H(belief) / (1 + cost). Expected
 * information gain is the entropy of the current belief — a claim
 * already near-certain either way teaches almost nothing. Returns
 * -1 on invalid candidate fields. Pure; mutates nothing. */
float active_learning_acquisition_score(const ActiveLearningCandidate* c);

/* Add a candidate claim. belief must be in (0,1) exclusive — a
 * claim held with certainty is not a learning candidate. Returns
 * the new id (>0), or -1 on invalid input, a duplicate open/
 * selected triple, or a full table. State untouched on failure. */
int active_learning_add_candidate(ActiveLearningState* s,
                                  const char* subject,
                                  const char* predicate,
                                  const char* object,
                                  float belief, float value, float cost);

/* Seed candidates from PROPOSED and DISPUTED knowledge-graph
 * assertions (never ACCEPTED — those need no test — and never
 * RETRACTED). Belief starts at the assertion confidence clamped
 * to [0.01,0.99]; the assertion id is recorded for provenance.
 * Duplicates (same assertion id or same live triple) are skipped.
 * Adds at most max_add. Returns the number added, or -1 on bad
 * arguments. Writes nothing to the knowledge graph. */
int active_learning_seed_from_knowledge_graph(ActiveLearningState* s,
                                              int max_add,
                                              float value, float cost);

/* Rank OPEN candidates by acquisition score, best first; ties
 * break to lower cost, then lower id, so ranking is fully
 * deterministic. Writes up to max_out ids, returns how many. */
int active_learning_rank(const ActiveLearningState* s,
                         int* ids_out, int max_out);

/* Select the best OPEN candidate whose score is at least
 * min_score and whose cost fits budget_cost, marking it SELECTED.
 * Returns its id. When nothing qualifies — empty table, all
 * resolved, best score below the bar, or best affordable score
 * below the bar — this abstains: returns 0 and counts the
 * abstention. Abstention is a measured outcome, never a silent
 * unbounded fallback. Returns -1 on invalid arguments. */
int active_learning_select_next(ActiveLearningState* s,
                                float min_score, float budget_cost);

/* Mark an OPEN candidate SELECTED without ranking (used when a
 * caller such as experiment_runner commits to a specific claim).
 * 0 on success, -1 otherwise. */
int active_learning_mark_selected(ActiveLearningState* s, int id);

/* Fold one scored outcome into a candidate's belief by Bayes'
 * rule. observed is 0 or 1; reliability is the probability the
 * observation channel reports the truth, in (0.5,1] — a channel
 * no better than chance carries no information and is rejected.
 * Realized gain is KL(posterior || prior) in bits (>= 0). The
 * candidate returns to OPEN, or RESOLVED when the posterior
 * leaves [0.05,0.95]. The realized gain (clamped to [0,1]) is
 * reported to curiosity as the scored reward for the subject.
 * Returns 0, or -1 with state untouched on invalid input. */
int active_learning_record_outcome(ActiveLearningState* s, int id,
                                   int observed, float reliability);

const ActiveLearningCandidate* active_learning_get(
    const ActiveLearningState* s, int id);

/* Typed MSG_REQUEST command envelope. Remote-origin messages are
 * rejected: acquisition decisions are local. Unknown ops and
 * malformed payloads reject (-1) with state untouched. SELECT
 * uses min_score/budget_cost; the pick is observable afterwards
 * in the module state's last_selected_id (0 = abstained). */
#define ACTIVE_LEARNING_COMMAND_MAGIC 0x414c434du /* "ALCM" */

typedef enum {
    ACTIVE_LEARNING_OP_ADD = 1,
    ACTIVE_LEARNING_OP_SELECT,
    ACTIVE_LEARNING_OP_OUTCOME
} ActiveLearningOp;

typedef struct {
    uint32_t magic;
    int32_t op;
    int32_t candidate_id;         /* OUTCOME */
    int32_t observed;             /* OUTCOME */
    float belief;                 /* ADD */
    float value;                  /* ADD */
    float cost;                   /* ADD */
    float min_score;              /* SELECT */
    float budget_cost;            /* SELECT */
    float reliability;            /* OUTCOME */
    char subject[ACTIVE_LEARNING_SUBJECT_MAX];
    char predicate[ACTIVE_LEARNING_PREDICATE_MAX];
    char object[ACTIVE_LEARNING_OBJECT_MAX];
} ActiveLearningCommandMsg;

int active_learning_handle_message(const Message* msg);

ActiveLearningState* active_learning_module_state(void);
Module* active_learning_module(void);

#endif
