#ifndef PLANNING_H
#define PLANNING_H

#define MAX_PLAN_STEPS 8
#ifndef MAX_PLANS
#define MAX_PLANS 16
#endif

typedef struct {
    char target_word[48];
    char steps[MAX_PLAN_STEPS][128];
    int step_count;
    int current_step;
    int active;
    float priority;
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
int  planning_next_action(char* output, int output_size);
void planning_mark_complete(int plan_idx);

#endif
