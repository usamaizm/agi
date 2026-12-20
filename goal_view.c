#include "goal_view.h"

#include <math.h>
#include <string.h>

static int text_valid(const char* text, size_t size) {
    return text && memchr(text, '\0', size) != NULL;
}

static GoalViewStatus cognition_status(int raw) {
    switch (raw) {
        case 0: return GOAL_VIEW_PENDING;
        case 1: return GOAL_VIEW_ACTIVE;
        case 2: return GOAL_VIEW_COMPLETED;
        case 3: return GOAL_VIEW_FAILED;
        case 4: return GOAL_VIEW_REJECTED;
        default: return GOAL_VIEW_UNKNOWN;
    }
}

static GoalViewStatus planning_status(PlanningStatus raw) {
    switch (raw) {
        case PLAN_ACTIVE: return GOAL_VIEW_ACTIVE;
        case PLAN_COMPLETED: return GOAL_VIEW_COMPLETED;
        case PLAN_FAILED: return GOAL_VIEW_FAILED;
        case PLAN_CANCELLED: return GOAL_VIEW_CANCELLED;
        default: return GOAL_VIEW_UNKNOWN;
    }
}

static GoalViewStatus goal_module_status(GoalStatus raw) {
    switch (raw) {
        case GOAL_PENDING: return GOAL_VIEW_PENDING;
        case GOAL_ACTIVE: return GOAL_VIEW_ACTIVE;
        case GOAL_COMPLETED: return GOAL_VIEW_COMPLETED;
        case GOAL_FAILED: return GOAL_VIEW_FAILED;
        case GOAL_CANCELLED: return GOAL_VIEW_CANCELLED;
        default: return GOAL_VIEW_UNKNOWN;
    }
}

static int validate(const Cognition* cognition,
                    const planning_state* planning,
                    const GoalState* goal_module) {
    if (cognition) {
        if (cognition->goal_count < 0 ||
            cognition->goal_count > MAX_PLANS) return -1;
        for (int i = 0; i < cognition->goal_count; i++) {
            const CognGoal* g = &cognition->goals[i];
            if (!text_valid(g->goal_text, sizeof(g->goal_text)) ||
                !isfinite(g->priority)) return -1;
        }
    }
    if (planning) {
        if (planning->plan_count < 0 ||
            planning->plan_count > MAX_PLANS) return -1;
        for (int i = 0; i < planning->plan_count; i++) {
            const learning_plan* p = &planning->plans[i];
            if (!text_valid(p->target_word, sizeof(p->target_word)) ||
                !isfinite(p->priority) ||
                p->step_count < 0 || p->step_count > MAX_PLAN_STEPS ||
                p->current_step < 0 ||
                p->current_step > p->step_count) return -1;
        }
    }
    if (goal_module) {
        if (goal_module->goal_count < 0 ||
            goal_module->goal_count > MAX_GOALS) return -1;
        for (int i = 0; i < goal_module->goal_count; i++) {
            const Goal* g = &goal_module->goals[i];
            if (!text_valid(g->description, sizeof(g->description)) ||
                !isfinite(g->priority) || !isfinite(g->progress))
                return -1;
        }
    }
    return 0;
}

int goal_view_collect(const Cognition* cognition,
                      const planning_state* planning,
                      const GoalState* goal_module,
                      GoalView* out) {
    if (!out || validate(cognition, planning, goal_module) != 0)
        return -1;

    GoalView view;
    memset(&view, 0, sizeof(view));

    if (cognition) {
        view.present |= GOAL_VIEW_PRESENT_COGNITION;
        view.cognition_count = cognition->goal_count;
        for (int i = 0; i < cognition->goal_count; i++) {
            const CognGoal* g = &cognition->goals[i];
            GoalViewEntry* e = &view.entries[view.count++];
            e->source = GOAL_VIEW_SOURCE_COGNITION;
            e->source_index = i;
            e->source_id = -1;
            memcpy(e->text, g->goal_text, sizeof(e->text));
            e->priority = g->priority;
            e->progress = -1.0f;
            e->step_current = -1;
            e->step_total = -1;
            e->status = cognition_status(g->status);
            e->raw_status = g->status;
        }
    }
    if (planning) {
        view.present |= GOAL_VIEW_PRESENT_PLANNING;
        view.planning_count = planning->plan_count;
        for (int i = 0; i < planning->plan_count; i++) {
            const learning_plan* p = &planning->plans[i];
            GoalViewEntry* e = &view.entries[view.count++];
            e->source = GOAL_VIEW_SOURCE_PLANNING;
            e->source_index = i;
            e->source_id = -1;
            memcpy(e->text, p->target_word, sizeof(p->target_word));
            e->priority = p->priority;
            e->progress = -1.0f;
            e->step_current = p->current_step;
            e->step_total = p->step_count;
            e->status = planning_status(p->status);
            e->raw_status = (int)p->status;
        }
    }
    if (goal_module) {
        view.present |= GOAL_VIEW_PRESENT_GOAL_MODULE;
        view.goal_module_count = goal_module->goal_count;
        for (int i = 0; i < goal_module->goal_count; i++) {
            const Goal* g = &goal_module->goals[i];
            GoalViewEntry* e = &view.entries[view.count++];
            e->source = GOAL_VIEW_SOURCE_GOAL_MODULE;
            e->source_index = i;
            e->source_id = g->id;
            memcpy(e->text, g->description, sizeof(e->text));
            e->priority = g->priority;
            e->progress = g->progress;
            e->step_current = -1;
            e->step_total = -1;
            e->status = goal_module_status(g->status);
            e->raw_status = (int)g->status;
        }
    }

    *out = view;
    return 0;
}

int goal_view_collect_live(const Cognition* cognition, GoalView* out) {
    return goal_view_collect(cognition, planning_get(),
                             goal_module_state(), out);
}
