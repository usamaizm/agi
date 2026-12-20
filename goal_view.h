#ifndef GOAL_VIEW_H
#define GOAL_VIEW_H

#include "cognition.h"
#include "goal.h"
#include "planning.h"

/*
 * Read-only unified view over the three goal representations:
 * cognition CognGoal entries, planning learning_plan entries, and
 * goal-module Goal entries.
 *
 * This is groundwork for unification, not unification itself: no
 * store is migrated, merged, deduplicated, or mutated, and no goal
 * is invented. Every entry is reported exactly as its source store
 * holds it, tagged with its source, source index, and raw status.
 * The unified status is a vocabulary mapping only; where a source
 * has no equivalent (for example cognition's rejected), the
 * distinct value is preserved rather than folded into another.
 * Progress is reported only where the source stores it (goal
 * module); elsewhere it is -1 (unreported), never derived.
 */

typedef enum {
    GOAL_VIEW_SOURCE_COGNITION = 0,
    GOAL_VIEW_SOURCE_PLANNING,
    GOAL_VIEW_SOURCE_GOAL_MODULE
} GoalViewSource;

typedef enum {
    GOAL_VIEW_PENDING = 0,
    GOAL_VIEW_ACTIVE,
    GOAL_VIEW_COMPLETED,
    GOAL_VIEW_FAILED,
    GOAL_VIEW_CANCELLED,
    GOAL_VIEW_REJECTED,
    GOAL_VIEW_UNKNOWN
} GoalViewStatus;

#define GOAL_VIEW_MAX_ENTRIES (MAX_PLANS + MAX_PLANS + MAX_GOALS)
#define GOAL_VIEW_PRESENT_COGNITION (1u << 0)
#define GOAL_VIEW_PRESENT_PLANNING (1u << 1)
#define GOAL_VIEW_PRESENT_GOAL_MODULE (1u << 2)

typedef struct {
    GoalViewSource source;
    int source_index;
    int source_id; /* goal-module id; -1 where the source has none */
    char text[64];
    float priority;
    float progress; /* exact stored progress, or -1 when unreported */
    int step_current; /* planning only; -1 elsewhere */
    int step_total; /* planning only; -1 elsewhere */
    GoalViewStatus status;
    int raw_status;
} GoalViewEntry;

typedef struct {
    GoalViewEntry entries[GOAL_VIEW_MAX_ENTRIES];
    int count;
    int cognition_count;
    int planning_count;
    int goal_module_count;
    unsigned present; /* GOAL_VIEW_PRESENT_* bitmask of non-NULL sources */
} GoalView;

/*
 * Collect the view. A NULL source is absent (reported in `present`,
 * contributes no entries), never treated as an empty-but-present
 * store. Returns 0 on success, -1 on invalid input (NULL view,
 * out-of-range counts, unterminated text, non-finite priority or
 * stored progress) with *out untouched.
 */
int goal_view_collect(const Cognition* cognition,
                      const planning_state* planning,
                      const GoalState* goal_module,
                      GoalView* out);

/* Live variant: planning_get() and goal_module_state() singletons,
 * read-only; neither is initialized or mutated here. */
int goal_view_collect_live(const Cognition* cognition, GoalView* out);

#endif
