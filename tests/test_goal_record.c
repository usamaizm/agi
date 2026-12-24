#include "goal_record.h"
#include "semantic_web.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static web_node fixture;
int semantic_web_find(const char* word) { (void)word; return -1; }
const web_node* semantic_web_node(int idx) {
    (void)idx; return &fixture;
}
void module_create(Module* m, const char* name, void* state,
                   ModuleInit init, ModuleRun run,
                   ModuleCleanup cleanup) {
    (void)m; (void)name; (void)state;
    (void)init; (void)run; (void)cleanup;
}

int main(void) {
    static Cognition cognition;
    static GoalState goals;
    memset(&cognition, 0, sizeof(cognition));
    memset(&goals, 0, sizeof(goals));
    strcpy(cognition.goals[0].goal_text, "learn sky");
    cognition.goals[0].priority = 0.7f;
    cognition.goals[0].status = 1; /* active */
    strcpy(cognition.goals[1].goal_text, "learn sea");
    cognition.goals[1].priority = 0.2f;
    cognition.goals[1].status = 4; /* rejected */
    cognition.goal_count = 2;
    goal_init(&goals);
    assert(goal_create(&goals, 41, "learn sky", 0.9f) == 0);
    assert(goal_activate(&goals, 41) == 0);
    goal_update(&goals, 41, 1.0f);
    assert(goal_complete(&goals, 41) == 0);

    GoalView view;
    assert(goal_view_collect(&cognition, NULL, &goals, &view) == 0);
    assert(view.count == 3);
    static GoalRecordSet set, again;
    assert(goal_record_migrate(&view, &set) == 0);
    /* Duplicate text merges into one canonical record. */
    assert(set.count == 2 && set.merged_duplicates == 1);
    const GoalRecord* sky = goal_record_find(&set, "learn sky");
    assert(sky && sky->id != 0);
    assert(sky->provenance_count == 2);
    assert(sky->sources == (GOAL_VIEW_PRESENT_COGNITION |
                            GOAL_VIEW_PRESENT_GOAL_MODULE));
    assert(sky->priority == 0.9f); /* max reported */
    assert(sky->progress == 1.0f);
    /* Active vs completed: conflict flagged, terminal wins. */
    assert(sky->status_conflict == 1 && set.conflicts == 1);
    assert(sky->status == GOAL_VIEW_COMPLETED);
    const GoalRecord* sea = goal_record_find(&set, "learn sea");
    assert(sea && sea->status == GOAL_VIEW_REJECTED);
    assert(sea->progress == -1.0f); /* never derived */
    assert(goal_record_find(&set, "absent") == NULL);
    /* Idempotent: same view, identical records. */
    assert(goal_record_migrate(&view, &again) == 0);
    assert(memcmp(&set, &again, sizeof(set)) == 0);
    /* Invalid input leaves out untouched. */
    again.count = 777;
    assert(goal_record_migrate(NULL, &again) == -1);
    assert(again.count == 777);
    puts("test_goal_record: OK");
    return 0;
}
