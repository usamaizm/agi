#include "cognition_focus.h"

#include <math.h>
#include <string.h>

static int bounded01(float v) { return isfinite(v) && v >= 0.0f && v <= 1.0f; }

static int valid_name(const char* name) {
    if (!name || !name[0]) return 0;
    size_t n = 0;
    while (n < COGNITION_FOCUS_NAME_MAX && name[n]) n++;
    return n < COGNITION_FOCUS_NAME_MAX;
}

void cognition_focus_init(CognitionFocusWorkspace* ws) {
    if (!ws) return;
    memset(ws, 0, sizeof(*ws));
    ws->initialized = 1;
}

static float ior_penalty(const CognitionFocusWorkspace* ws, const char* name, uint64_t tick) {
    for (int i = 0; i < COGNITION_FOCUS_IOR_SLOTS; i++) {
        const CognitionFocusSuppression* s = &ws->suppressed[i];
        if (s->name[0] && strcmp(s->name, name) == 0 && tick < s->until_tick) {
            uint64_t remaining = s->until_tick - tick;
            return COGNITION_FOCUS_IOR_PENALTY *
                   ((float)remaining / (float)COGNITION_FOCUS_IOR_TICKS);
        }
    }
    return 0.0f;
}

static void suppress(CognitionFocusWorkspace* ws, const char* name, uint64_t tick) {
    int slot = -1;
    for (int i = 0; i < COGNITION_FOCUS_IOR_SLOTS; i++) {
        if (!ws->suppressed[i].name[0] || tick >= ws->suppressed[i].until_tick ||
            strcmp(ws->suppressed[i].name, name) == 0) { slot = i; break; }
    }
    if (slot < 0) slot = 0; /* bounded: oldest slot reused, documented cap */
    memset(&ws->suppressed[slot], 0, sizeof(ws->suppressed[slot]));
    memcpy(ws->suppressed[slot].name, name, strlen(name) + 1);
    ws->suppressed[slot].until_tick = tick + COGNITION_FOCUS_IOR_TICKS;
}

int cognition_focus_select(CognitionFocusWorkspace* ws,
                           const CognitionFocusCandidate* candidates,
                           int candidate_count, float threshold,
                           uint64_t tick) {
    if (!ws || !ws->initialized || candidate_count < 0 ||
        candidate_count > COGNITION_FOCUS_MAX_CANDIDATES ||
        (candidate_count > 0 && !candidates) ||
        !isfinite(threshold) || threshold < 0.0f || threshold > 1.5f ||
        tick < ws->last_tick)
        return -1;
    for (int i = 0; i < candidate_count; i++) {
        const CognitionFocusCandidate* c = &candidates[i];
        if (!valid_name(c->name) || !bounded01(c->activation) ||
            !bounded01(c->novelty) || !bounded01(c->relevance) ||
            !bounded01(c->urgency))
            return -1;
        for (int j = 0; j < i; j++)
            if (strcmp(candidates[j].name, c->name) == 0) return -1;
    }

    CognitionFocusEntry ranked[COGNITION_FOCUS_MAX_CANDIDATES];
    int ranked_count = 0;
    double mean = 0.0;
    for (int i = 0; i < candidate_count; i++) {
        const CognitionFocusCandidate* c = &candidates[i];
        float raw = 0.40f * c->activation + 0.25f * c->novelty +
                    0.25f * c->relevance + 0.10f * c->urgency;
        memset(&ranked[ranked_count], 0, sizeof(ranked[0]));
        memcpy(ranked[ranked_count].name, c->name, strlen(c->name) + 1);
        ranked[ranked_count].score = raw;
        ranked[ranked_count].admitted_tick = tick;
        mean += raw;
        ranked_count++;
    }
    if (ranked_count > 0) mean /= ranked_count;
    for (int i = 0; i < ranked_count; i++) {
        float contrast = ranked[i].score - (float)mean;
        ranked[i].effective_score = ranked[i].score + 0.5f * contrast -
            ior_penalty(ws, ranked[i].name, tick);
    }
    /* Insertion sort: bounded, deterministic name tie-break. */
    for (int i = 1; i < ranked_count; i++) {
        CognitionFocusEntry key = ranked[i];
        int j = i - 1;
        while (j >= 0 && (ranked[j].effective_score < key.effective_score ||
               (ranked[j].effective_score == key.effective_score &&
                strcmp(ranked[j].name, key.name) > 0))) {
            ranked[j + 1] = ranked[j];
            j--;
        }
        ranked[j + 1] = key;
    }

    CognitionFocusEntry next[COGNITION_FOCUS_CAPACITY];
    int next_count = 0;
    uint64_t overflow = 0;
    for (int i = 0; i < ranked_count; i++) {
        if (ranked[i].effective_score < threshold) continue;
        if (next_count < COGNITION_FOCUS_CAPACITY) next[next_count++] = ranked[i];
        else overflow++;
    }

    /* Evicted previous occupants get inhibition of return. */
    for (int i = 0; i < ws->count; i++) {
        int kept = 0;
        for (int j = 0; j < next_count; j++)
            if (strcmp(ws->entries[i].name, next[j].name) == 0) kept = 1;
        if (!kept) { suppress(ws, ws->entries[i].name, tick); ws->evictions++; }
    }
    memset(ws->entries, 0, sizeof(ws->entries));
    if (next_count > 0) memcpy(ws->entries, next, sizeof(next[0]) * (size_t)next_count);
    ws->count = next_count;
    ws->last_tick = tick;
    ws->selections++;
    ws->admissions += (uint64_t)next_count;
    ws->overflow += overflow;
    if (next_count == 0) ws->abstentions++;
    return next_count;
}

int cognition_focus_workspace_count(const CognitionFocusWorkspace* ws) {
    return (ws && ws->initialized) ? ws->count : -1;
}

const CognitionFocusEntry* cognition_focus_at(const CognitionFocusWorkspace* ws, int index) {
    if (!ws || !ws->initialized || index < 0 || index >= ws->count) return NULL;
    return &ws->entries[index];
}

bool cognition_focus_contains(const CognitionFocusWorkspace* ws, const char* name) {
    if (!ws || !ws->initialized || !name) return false;
    for (int i = 0; i < ws->count; i++)
        if (strcmp(ws->entries[i].name, name) == 0) return true;
    return false;
}
