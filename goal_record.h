#ifndef GOAL_RECORD_H
#define GOAL_RECORD_H

#include "goal_view.h"

/*
 * Single canonical goal record + migration path beyond goal_view.
 *
 * goal_view reports the three legacy stores exactly; this layer
 * migrates that view into one record per distinct goal text.
 * Entries with identical text across sources merge into one record
 * with every provenance kept; nothing is invented and no legacy
 * store is mutated. Where merged sources disagree on status, the
 * record carries status_conflict and each source's status, with
 * the canonical status chosen by documented precedence (terminal
 * states outrank active/pending) rather than silently dropping
 * the disagreement. Progress/steps are carried only where a
 * source reported them (-1 otherwise), never derived.
 * Migration is deterministic and idempotent: migrating the same
 * view twice yields identical records.
 */

#define GOAL_RECORD_MAX_PROVENANCE 3

typedef struct {
    GoalViewSource source;
    int source_index;
    int source_id;
    GoalViewStatus status;
    int raw_status;
} GoalProvenance;

typedef struct {
    unsigned id; /* deterministic FNV-1a of text, nonzero */
    char text[64];
    float priority; /* max reported priority */
    float progress; /* reported progress or -1 */
    int step_current;
    int step_total;
    GoalViewStatus status;
    int status_conflict;
    unsigned sources; /* GOAL_VIEW_PRESENT_* bitmask */
    GoalProvenance provenance[GOAL_RECORD_MAX_PROVENANCE];
    int provenance_count;
} GoalRecord;

typedef struct {
    GoalRecord records[GOAL_VIEW_MAX_ENTRIES];
    int count;
    int merged_duplicates;
    int conflicts;
} GoalRecordSet;

/* Migrate a collected view. Returns 0, or -1 invalid (out untouched). */
int goal_record_migrate(const GoalView* view, GoalRecordSet* out);

/* Convenience: collect live stores then migrate. */
int goal_record_migrate_live(const Cognition* cognition,
                             GoalRecordSet* out);

/* Find by exact text; NULL if absent/invalid. */
const GoalRecord* goal_record_find(const GoalRecordSet* set,
                                   const char* text);

#endif
