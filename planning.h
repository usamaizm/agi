#ifndef PLANNING_H
#define PLANNING_H

#include <stdbool.h>

#define MAX_PLAN_STEPS 8
#ifndef MAX_PLANS
#define MAX_PLANS 16
#endif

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
/* Returns the current proposal without advancing the plan. */
int  planning_next_action(char* output, int output_size);
/* Explicitly report an externally verified step outcome. */
int planning_mark_step_result(int plan_idx, bool succeeded);
/* Deprecated compatibility shim: does not complete a plan because it
 * carries no per-step outcome evidence. Use planning_mark_step_result(). */
void planning_mark_complete(int plan_idx);
int planning_cancel(int plan_idx);

#endif
