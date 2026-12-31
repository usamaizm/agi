#ifndef COGNITION_FOCUS_H
#define COGNITION_FOCUS_H

/*
 * cognition_focus.h — capacity-limited focus of attention.
 *
 * Candidates bid with bounded activation/novelty/relevance/urgency.
 * Selection scores each bid, adds a contrast term (bid minus the
 * candidate mean), subtracts a decaying inhibition-of-return (IOR)
 * penalty for recently evicted items, and admits at most
 * COGNITION_FOCUS_CAPACITY items at or above the caller's threshold.
 * Admission is the gate: cognition admits only focused concepts to
 * working memory. If nothing clears the threshold the workspace
 * abstains (empty focus) rather than promoting the least-bad item.
 * Deterministic: equal effective scores break ties by name.
 * Runtime-only state; not persisted, not a registered module.
 */

#include <stdbool.h>
#include <stdint.h>

#define COGNITION_FOCUS_CAPACITY 4
#define COGNITION_FOCUS_MAX_CANDIDATES 128
#define COGNITION_FOCUS_NAME_MAX 48
#define COGNITION_FOCUS_IOR_SLOTS 16
#define COGNITION_FOCUS_IOR_TICKS 3
#define COGNITION_FOCUS_IOR_PENALTY 0.35f

typedef struct {
    char name[COGNITION_FOCUS_NAME_MAX];
    float activation; /* 0..1 */
    float novelty;    /* 0..1 */
    float relevance;  /* 0..1, goal relevance as asserted by caller */
    float urgency;    /* 0..1 */
} CognitionFocusCandidate;

typedef struct {
    char name[COGNITION_FOCUS_NAME_MAX];
    float score;           /* raw weighted bid */
    float effective_score; /* contrast- and IOR-adjusted */
    uint64_t admitted_tick;
} CognitionFocusEntry;

typedef struct {
    char name[COGNITION_FOCUS_NAME_MAX];
    uint64_t until_tick; /* exclusive */
} CognitionFocusSuppression;

typedef struct {
    CognitionFocusEntry entries[COGNITION_FOCUS_CAPACITY];
    int count;
    CognitionFocusSuppression suppressed[COGNITION_FOCUS_IOR_SLOTS];
    uint64_t last_tick;
    int initialized;
    uint64_t selections;
    uint64_t admissions;
    uint64_t evictions;
    uint64_t abstentions;
    uint64_t overflow; /* eligible candidates beyond capacity */
} CognitionFocusWorkspace;

void cognition_focus_init(CognitionFocusWorkspace* ws);

/* Select the focus for tick. threshold must be finite in [0,1.5];
 * ticks must not regress. Returns admitted count (>=0), or -1 on
 * invalid input with the workspace untouched. */
int cognition_focus_select(CognitionFocusWorkspace* ws,
                           const CognitionFocusCandidate* candidates,
                           int candidate_count, float threshold,
                           uint64_t tick);

int cognition_focus_workspace_count(const CognitionFocusWorkspace* ws);
const CognitionFocusEntry* cognition_focus_at(const CognitionFocusWorkspace* ws, int index);
bool cognition_focus_contains(const CognitionFocusWorkspace* ws, const char* name);

#endif
