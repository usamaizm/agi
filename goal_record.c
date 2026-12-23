#include "goal_record.h"

#include <math.h>
#include <string.h>

static unsigned text_id(const char* text) {
    unsigned h = 2166136261u;
    for (const unsigned char* p = (const unsigned char*)text; *p; p++) {
        h ^= *p;
        h *= 16777619u;
    }
    return h ? h : 1u;
}

static int precedence(GoalViewStatus s) {
    switch (s) {
        case GOAL_VIEW_COMPLETED: return 6;
        case GOAL_VIEW_FAILED: return 5;
        case GOAL_VIEW_CANCELLED: return 4;
        case GOAL_VIEW_REJECTED: return 3;
        case GOAL_VIEW_ACTIVE: return 2;
        case GOAL_VIEW_PENDING: return 1;
        default: return 0;
    }
}

int goal_record_migrate(const GoalView* view, GoalRecordSet* out) {
    if (!view || !out || view->count < 0 ||
        view->count > GOAL_VIEW_MAX_ENTRIES) return -1;
    for (int i = 0; i < view->count; i++) {
        const GoalViewEntry* e = &view->entries[i];
        if (!memchr(e->text, '\0', sizeof(e->text)) ||
            !isfinite(e->priority)) return -1;
    }
    GoalRecordSet set;
    memset(&set, 0, sizeof(set));
    for (int i = 0; i < view->count; i++) {
        const GoalViewEntry* e = &view->entries[i];
        GoalRecord* r = NULL;
        for (int j = 0; j < set.count; j++)
            if (strcmp(set.records[j].text, e->text) == 0) {
                r = &set.records[j];
                break;
            }
        if (!r) {
            r = &set.records[set.count++];
            r->id = text_id(e->text);
            memcpy(r->text, e->text, sizeof(r->text));
            r->priority = e->priority;
            r->progress = -1.0f;
            r->step_current = -1;
            r->step_total = -1;
            r->status = e->status;
        } else {
            set.merged_duplicates++;
            if (e->priority > r->priority) r->priority = e->priority;
            if (e->status != r->status) {
                if (!r->status_conflict) set.conflicts++;
                r->status_conflict = 1;
                if (precedence(e->status) > precedence(r->status))
                    r->status = e->status;
            }
        }
        if (e->progress >= 0.0f) r->progress = e->progress;
        if (e->step_total >= 0) {
            r->step_current = e->step_current;
            r->step_total = e->step_total;
        }
        r->sources |= (1u << (unsigned)e->source);
        if (r->provenance_count < GOAL_RECORD_MAX_PROVENANCE) {
            GoalProvenance* p =
                &r->provenance[r->provenance_count++];
            p->source = e->source;
            p->source_index = e->source_index;
            p->source_id = e->source_id;
            p->status = e->status;
            p->raw_status = e->raw_status;
        }
    }
    *out = set;
    return 0;
}

int goal_record_migrate_live(const Cognition* cognition,
                             GoalRecordSet* out) {
    GoalView view;
    if (goal_view_collect_live(cognition, &view) != 0) return -1;
    return goal_record_migrate(&view, out);
}

const GoalRecord* goal_record_find(const GoalRecordSet* set,
                                   const char* text) {
    if (!set || !text) return NULL;
    for (int i = 0; i < set->count; i++)
        if (strcmp(set->records[i].text, text) == 0)
            return &set->records[i];
    return NULL;
}
