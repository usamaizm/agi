#include "goal.h"

#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

void module_create(Module* m, const char* name, void* state,
                   ModuleInit init, ModuleRun run, ModuleCleanup cleanup) {
    (void)m; (void)name; (void)state; (void)init; (void)run; (void)cleanup;
}

int main(void) {
    /* Typed local message path: explicit transitions only. */
    GoalState* message_goals = goal_module_state();
    goal_init(message_goals);
    Message gm = {0};
    GoalCommandMsg gc = {0};
    gc.command = GOAL_COMMAND_CREATE;
    gc.id = 41;
    gc.priority = 0.7f;
    strcpy(gc.description, "complete a verified task");
    gm.type = MSG_REQUEST;
    gm.size = sizeof(gc);
    memcpy(gm.data, &gc, sizeof(gc));
    assert(goal_handle_message(&gm) == 0);
    assert(message_goals->goal_count == 1);
    assert(message_goals->goals[0].status == GOAL_PENDING);

    memset(&gc, 0, sizeof(gc));
    gc.command = GOAL_COMMAND_ACTIVATE;
    gc.id = 41;
    memcpy(gm.data, &gc, sizeof(gc));
    assert(goal_handle_message(&gm) == 0);
    gc.command = GOAL_COMMAND_UPDATE;
    gc.progress = 0.4f;
    memcpy(gm.data, &gc, sizeof(gc));
    assert(goal_handle_message(&gm) == 0);
    assert(message_goals->goals[0].progress == 0.4f);
    gc.command = GOAL_COMMAND_COMPLETE;
    gc.progress = 0.0f;
    memcpy(gm.data, &gc, sizeof(gc));
    assert(goal_handle_message(&gm) == 0);
    assert(message_goals->goals[0].status == GOAL_COMPLETED);

    int message_goal_count_before = message_goals->goal_count;
    memset(&gc, 0, sizeof(gc));
    gc.command = GOAL_COMMAND_CREATE;
    gc.id = 42;
    gc.priority = 1.5f;
    strcpy(gc.description, "invalid priority");
    memcpy(gm.data, &gc, sizeof(gc));
    assert(goal_handle_message(&gm) == -1);
    assert(message_goals->goal_count == message_goal_count_before);
    gc.priority = 0.5f;
    gc.description[63] = 'x';
    memcpy(gm.data, &gc, sizeof(gc));
    assert(goal_handle_message(&gm) == -1);
    assert(message_goals->goal_count == message_goal_count_before);
    gc.description[63] = 0;
    memcpy(gm.data, &gc, sizeof(gc));
    gm.is_remote = 1;
    assert(goal_handle_message(&gm) == -1);
    gm.is_remote = 0;
    gm.size--;
    assert(goal_handle_message(&gm) == -1);
    gm.size = sizeof(gc);
    gm.type = MSG_NOTIFY;
    assert(goal_handle_message(&gm) == -1);
    assert(message_goals->goal_count == message_goal_count_before);

    GoalState state;
    goal_init(&state);
    assert(state.goal_count == 0);
    assert(state.current_goal == -1);

    assert(goal_create(&state, 0, "invalid id", 0.5f) == -1);
    assert(goal_create(&state, 1, "", 0.5f) == -1);
    assert(goal_create(&state, 1, "bad priority", NAN) == -1);

    char long_desc[80];
    memset(long_desc, 'g', sizeof(long_desc));
    long_desc[sizeof(long_desc) - 1] = '\0';
    assert(goal_create(&state, 1, long_desc, 0.5f) == -1);

    assert(goal_create(&state, 1, "collect evidence", 0.8f) == 0);
    assert(goal_create(&state, 1, "duplicate id", 0.5f) == -1);
    goal_add(&state, 2, "summarize evidence", 0.6f);
    assert(state.goal_count == 2);
    assert(state.goals[0].status == GOAL_PENDING);

    goal_run(&state);
    assert(state.current_goal == 0);
    assert(state.goals[0].status == GOAL_ACTIVE);
    assert(goal_activate(&state, 2) == -1); /* one active goal at a time */

    goal_update(&state, 1, 0.5f);
    assert(state.goals[0].progress == 0.5f);
    goal_update(&state, 1, NAN);
    assert(state.goals[0].progress == 0.5f);
    goal_update(&state, 1, 1.0f);
    goal_run(&state);
    assert(state.goals[0].status == GOAL_ACTIVE); /* progress is not completion */

    assert(goal_complete(&state, 1) == 0);
    assert(state.goals[0].status == GOAL_COMPLETED);
    assert(state.goals[0].completed == 1);
    assert(goal_complete(&state, 1) == -1);

    goal_run(&state);
    assert(state.current_goal == 1);
    assert(state.goals[1].status == GOAL_ACTIVE);
    assert(goal_fail(&state, 2) == 0);
    assert(state.goals[1].status == GOAL_FAILED);
    assert(goal_cancel(&state, 2) == -1);

    assert(goal_create(&state, 3, "third goal", 0.4f) == 2);
    goal_run(&state);
    assert(state.goals[2].status == GOAL_ACTIVE);
    assert(goal_cancel(&state, 3) == 0);
    goal_run(&state);
    assert(state.current_goal == -1);

    int before = state.goal_count;
    goal_self_improve(&state);
    assert(state.goal_count == before);
    assert(state.goals[0].priority == 0.8f);

    for (int id = 4; state.goal_count < MAX_GOALS; id++) {
        int expected_index = state.goal_count;
        assert(goal_create(&state, id, "bounded goal", 0.5f) == expected_index);
    }
    assert(goal_create(&state, 100, "overflow", 0.5f) == -1);

    assert(goal_progress(&state, 100.0f) == 1.0f);
    assert(goal_progress(&state, -1.0f) == 0.0f);
    goal_set_target(&state, NAN);
    assert(goal_progress(&state, 10.0f) == 0.2f);

    puts("explicit goal lifecycle tests passed");
    return 0;
}
