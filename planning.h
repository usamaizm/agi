#ifndef PLANNING_H
#define PLANNING_H

#include <stdbool.h>
#include <stdint.h>
#include "port.h"

#define MAX_PLAN_STEPS 8
#ifndef MAX_PLANS
#define MAX_PLANS 16
#endif
#define PLANNING_CMD_MAGIC 0x504c4e31u
typedef enum { PLANNING_CMD_CREATE=1, PLANNING_CMD_NEXT=2, PLANNING_CMD_RESULT=3, PLANNING_CMD_CANCEL=4 } PlanningCmdOp;
typedef struct { uint32_t magic; int32_t op; int32_t plan_idx; int32_t succeeded; unsigned long long offer_token; char target_word[48]; } PlanningCmdMsg;
/* Handler tranche 5: typed MSG_REQUEST commands invoking real planning APIs.
 * Remote-origin, bad magic/op, unterminated target reject fail-closed.
 * NEXT offers a step (issues token, observable via planning_offer_token);
 * RESULT requires the outstanding token exactly. */
int planning_handle_message(const Message* msg);

typedef enum {
    PLAN_ACTIVE = 0,
    PLAN_COMPLETED,
    PLAN_FAILED,
    PLAN_CANCELLED
} PlanningStatus;

typedef struct {
    char target_word[48];
    char steps[MAX_PLAN_STEPS][128];
    int step_count;
    int current_step;
    int step_offered;
    /* Per-offer identity: a fresh monotonic token is issued every time a
     * step is offered (see planning_next_action). 0 means no offer is
     * outstanding. An outcome is accepted only when it carries the token
     * of the currently outstanding offer, so a delayed result for an
     * earlier step can never be mistaken for the result of a later one. */
    unsigned long long offer_token;
    int active;
    float priority;
    PlanningStatus status;
} learning_plan;

typedef struct {
    learning_plan plans[MAX_PLANS];
    int plan_count;
    int plans_completed;
} planning_state;

void planning_init(void);
planning_state* planning_get(void);
int  planning_create(const char* target_word);
void planning_tick(void);
/* Returns the current proposal without advancing the plan. Offering a
 * step issues a fresh per-offer token (see planning_offer_token) and
 * supersedes any earlier outstanding offer for the same plan. */
int  planning_next_action(char* output, int output_size);
/* Token of the currently outstanding offer for a plan, or 0 when no
 * offer is outstanding (never offered, already consumed, or cancelled).
 * The executor records this token alongside the offered step and
 * reports it back with the outcome. */
unsigned long long planning_offer_token(int plan_idx);
/* Explicitly report an externally verified step outcome. The outcome is
 * accepted only when offer_token matches the currently outstanding
 * offer for this plan. A stale, duplicate, wrong-plan, wrong-step, or
 * post-cancel outcome is rejected (returns -1) and leaves all plan
 * state unchanged: no step advance, no status change, no counter
 * change. A rejected outcome never completes or fails a plan. */
int planning_mark_step_result(int plan_idx, unsigned long long offer_token, bool succeeded);
int planning_cancel(int plan_idx);
/* Persistence support: the next offer token to be issued, so a
 * restored process never reissues a token an earlier process used.
 * planning_restore_next_offer_token rejects 0 and any value that
 * would reuse a currently outstanding offer token. */
unsigned long long planning_next_offer_token(void);
int planning_restore_next_offer_token(unsigned long long next_token);

#endif
