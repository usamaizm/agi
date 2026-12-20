#include "goal_view.h"
#include "semantic_web.h"

#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

/* Link stubs: planning.c and goal.c only. */
static web_node fixture;
int semantic_web_find(const char* word) {
    (void)word;
    return -1;
}
const web_node* semantic_web_node(int idx) {
    (void)idx;
    return &fixture;
}
void module_create(Module* m, const char* name, void* state,
                   ModuleInit init, ModuleRun run, ModuleCleanup cleanup) {
    (void)m; (void)name; (void)state;
    (void)init; (void)run; (void)cleanup;
}

int main(void) {
    static Cognition cognition;
    static planning_state planning;
    static GoalState goals;
    memset(&cognition, 0, sizeof(cognition));
    memset(&planning, 0, sizeof(planning));
    memset(&goals, 0, sizeof(goals));

    /* Empty but present stores report zero, distinctly from absent. */
    GoalView view;
    assert(goal_view_collect(&cognition, &planning, &goals, &view) == 0);
    assert(view.count == 0 && view.cognition_count == 0);
    assert(view.present == (GOAL_VIEW_PRESENT_COGNITION |
                            GOAL_VIEW_PRESENT_PLANNING |
                            GOAL_VIEW_PRESENT_GOAL_MODULE));
    assert(goal_view_collect(NULL, NULL, NULL, &view) == 0);
    assert(view.count == 0 && view.present == 0);

    strcpy(cognition.goals[0].goal_text, "learn sky");
    cognition.goals[0].priority = 0.7f;
    cognition.goals[0].status = 1; /* active */
    strcpy(cognition.goals[1].goal_text, "learn sea");
    cognition.goals[1].priority = 0.2f;
    cognition.goals[1].status = 4; /* rejected: preserved, not folded */
    cognition.goal_count = 2;

    planning_init();
    assert(planning_create("quasar") == 0);
    planning = *planning_get();
    planning.plans[0].current_step = 0;

    goal_init(&goals);
    assert(goal_create(&goals, 41, "complete a verified task", 0.9f) == 0);
    assert(goal_activate(&goals, 41) == 0);
    goal_update(&goals, 41, 0.4f);

    static Cognition cognition_before;
    static planning_state planning_before;
    static GoalState goals_before;
    cognition_before = cognition;
    planning_before = planning;
    goals_before = goals;

    assert(goal_view_collect(&cognition, &planning, &goals, &view) == 0);
    assert(view.count == 4);
    assert(view.cognition_count == 2 && view.planning_count == 1);
    assert(view.goal_module_count == 1);

    const GoalViewEntry* e = &view.entries[0];
    assert(e->source == GOAL_VIEW_SOURCE_COGNITION);
    assert(e->source_index == 0 && e->source_id == -1);
    assert(strcmp(e->text, "learn sky") == 0);
    assert(e->priority == 0.7f && e->progress == -1.0f);
    assert(e->step_current == -1 && e->step_total == -1);
    assert(e->status == GOAL_VIEW_ACTIVE && e->raw_status == 1);

    e = &view.entries[1];
    assert(e->status == GOAL_VIEW_REJECTED && e->raw_status == 4);

    e = &view.entries[2];
    assert(e->source == GOAL_VIEW_SOURCE_PLANNING);
    assert(strcmp(e->text, "quasar") == 0);
    assert(e->priority == planning.plans[0].priority);
    assert(e->progress == -1.0f); /* never derived from steps */
    assert(e->step_current == 0 && e->step_total == 1);
    assert(e->status == GOAL_VIEW_ACTIVE);
    assert(e->raw_status == (int)PLAN_ACTIVE);

    e = &view.entries[3];
    assert(e->source == GOAL_VIEW_SOURCE_GOAL_MODULE);
    assert(e->source_id == 41);
    assert(strcmp(e->text, "complete a verified task") == 0);
    assert(e->priority == 0.9f && e->progress == 0.4f);
    assert(e->status == GOAL_VIEW_ACTIVE);
    assert(e->raw_status == (int)GOAL_ACTIVE);

    /* Read-only: no source store changed. */
    assert(memcmp(&cognition, &cognition_before, sizeof(cognition)) == 0);
    assert(memcmp(&planning, &planning_before, sizeof(planning)) == 0);
    assert(memcmp(&goals, &goals_before, sizeof(goals)) == 0);

    /* Unknown raw status is preserved, not guessed. */
    cognition.goals[0].status = 99;
    assert(goal_view_collect(&cognition, NULL, NULL, &view) == 0);
    assert(view.entries[0].status == GOAL_VIEW_UNKNOWN);
    assert(view.entries[0].raw_status == 99);
    cognition.goals[0].status = 1;

    /* Invalid input rejects with the output untouched. */
    GoalView sentinel;
    memset(&sentinel, 0xA5, sizeof(sentinel));
    view = sentinel;
    cognition.goal_count = MAX_PLANS + 1;
    assert(goal_view_collect(&cognition, NULL, NULL, &view) == -1);
    assert(memcmp(&view, &sentinel, sizeof(view)) == 0);
    cognition.goal_count = 2;
    cognition.goals[0].priority = NAN;
    assert(goal_view_collect(&cognition, NULL, NULL, &view) == -1);
    assert(memcmp(&view, &sentinel, sizeof(view)) == 0);
    cognition.goals[0].priority = 0.7f;
    memset(cognition.goals[0].goal_text, 'x',
           sizeof(cognition.goals[0].goal_text));
    assert(goal_view_collect(&cognition, NULL, NULL, &view) == -1);
    assert(memcmp(&view, &sentinel, sizeof(view)) == 0);
    assert(goal_view_collect(&cognition, NULL, NULL, NULL) == -1);

    /* Live variant reads the singletons without initializing them. */
    assert(goal_view_collect_live(NULL, &view) == 0);
    assert(view.present == (GOAL_VIEW_PRESENT_PLANNING |
                            GOAL_VIEW_PRESENT_GOAL_MODULE));
    assert(view.planning_count == 1); /* quasar plan created above */

    puts("test_goal_view: OK");
    return 0;
}
