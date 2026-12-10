#include "goal.h"

#include <math.h>
#include <string.h>
#include <time.h>

static int goal_index(const GoalState* g, int id) {
    if (!g || id <= 0 || g->goal_count < 0 || g->goal_count > MAX_GOALS)
        return -1;
    for (int i = 0; i < g->goal_count; i++)
        if (g->goals[i].id == id) return i;
    return -1;
}

int goal_create(GoalState* g, int id, const char* desc, float priority) {
    if (!g || id <= 0 || !desc || !desc[0] ||
        strlen(desc) >= sizeof(g->goals[0].description) ||
        !isfinite(priority) || priority < 0.0f || priority > 1.0f ||
        g->goal_count < 0 || g->goal_count >= MAX_GOALS ||
        goal_index(g, id) >= 0) return -1;

    Goal* goal = &g->goals[g->goal_count];
    memset(goal, 0, sizeof(*goal));
    goal->id = id;
    memcpy(goal->description, desc, strlen(desc) + 1);
    goal->priority = priority;
    goal->status = GOAL_PENDING;
    goal->created_at = time(NULL);
    goal->last_check = goal->created_at;
    return g->goal_count++;
}

void goal_add(GoalState* g, int id, const char* desc, float priority) {
    (void)goal_create(g, id, desc, priority);
}

int goal_activate(GoalState* g, int id) {
    int idx = goal_index(g, id);
    if (idx < 0 || g->goals[idx].status != GOAL_PENDING) return -1;
    for (int i = 0; i < g->goal_count; i++)
        if (g->goals[i].status == GOAL_ACTIVE) return -1;
    g->goals[idx].status = GOAL_ACTIVE;
    g->goals[idx].last_check = time(NULL);
    g->current_goal = idx;
    return 0;
}

static int goal_set_terminal(GoalState* g, int id, GoalStatus status) {
    int idx = goal_index(g, id);
    if (idx < 0 || g->goals[idx].status != GOAL_ACTIVE) return -1;
    Goal* goal = &g->goals[idx];
    goal->status = status;
    goal->completed = status == GOAL_COMPLETED;
    goal->last_check = time(NULL);
    return 0;
}

int goal_complete(GoalState* g, int id) {
    return goal_set_terminal(g, id, GOAL_COMPLETED);
}

int goal_fail(GoalState* g, int id) {
    return goal_set_terminal(g, id, GOAL_FAILED);
}

int goal_cancel(GoalState* g, int id) {
    return goal_set_terminal(g, id, GOAL_CANCELLED);
}

void goal_update(GoalState* g, int id, float progress) {
    int idx = goal_index(g, id);
    if (idx < 0 || g->goals[idx].status != GOAL_ACTIVE ||
        !isfinite(progress) || progress < 0.0f || progress > 1.0f) return;
    g->goals[idx].progress = progress;
    g->goals[idx].last_check = time(NULL);
}

void goal_check_and_advance(GoalState* g) {
    if (!g || g->goal_count <= 0 || g->goal_count > MAX_GOALS) return;
    for (int i = 0; i < g->goal_count; i++)
        if (g->goals[i].status == GOAL_ACTIVE) return;

    int start = (g->current_goal >= 0 && g->current_goal < g->goal_count)
                    ? (g->current_goal + 1) % g->goal_count : 0;
    for (int offset = 0; offset < g->goal_count; offset++) {
        int idx = (start + offset) % g->goal_count;
        if (g->goals[idx].status == GOAL_PENDING) {
            (void)goal_activate(g, g->goals[idx].id);
            return;
        }
    }
    g->current_goal = -1;
}

void goal_self_improve(GoalState* g) {
    /*
     * Legacy compatibility hook. Goals and priorities are changed only by
     * explicit APIs; aggregate metrics cannot rewrite objectives or claim
     * that an outcome was achieved.
     */
    (void)g;
}

void goal_init(void* state) {
    GoalState* g = (GoalState*)state;
    if (!g) return;
    memset(g, 0, sizeof(*g));
    g->target = 50.0f;
    g->threshold = 0.8f;
    g->current_goal = -1;
}

void goal_run(void* state) {
    GoalState* g = (GoalState*)state;
    if (!g) return;
    /* Select only an explicitly created pending goal; never execute actions. */
    goal_check_and_advance(g);
}

void goal_cleanup(void* state) {
    (void)state;
}

void goal_set_target(GoalState* g, float target) {
    if (g && isfinite(target) && target > 0.0f) g->target = target;
}

float goal_progress(GoalState* g, float current) {
    if (!g || !isfinite(g->target) || g->target <= 0.0f ||
        !isfinite(current)) return 0.0f;
    float p = current / g->target;
    if (p > 1.0f) p = 1.0f;
    if (p < 0.0f) p = 0.0f;
    return p;
}

static GoalState goal_state = {0};

GoalState* goal_module_state(void) {
    return &goal_state;
}

Module* goal_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "goal", &goal_state, goal_init, goal_run, goal_cleanup);
    }
    return &m;
}
