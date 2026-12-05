#include "history.h"
#include "knowledge.h"
#include "ai.h"
#include "brain.h"
#include <stdio.h>
#include <string.h>
#include <time.h>

static HistoryState history_state = {0};

void history_init(void* state) {
    HistoryState* h = (HistoryState*)state;
    h->event_count = 0;
    h->current_index = 0;
    h->total_thoughts = 0;
    h->total_actions = 0;
    h->total_learnings = 0;
    h->session_start = time(NULL);
    h->memory_strength = 1.0f;
    printf("[History] Module initialized\n");
}

void history_record(HistoryState* h, EventType type, const char* description, float value, int module_id) {
    if (!h || !description) return;
    if (h->event_count >= MAX_HISTORY_EVENTS) {
        h->current_index = (h->current_index + 1) % MAX_HISTORY_EVENTS;
    } else {
        h->event_count++;
    }

    HistoryEvent* evt = &h->events[h->current_index];
    evt->timestamp = time(NULL);
    evt->type = type;
    strncpy(evt->description, description, 127);
    evt->description[127] = '\0';
    evt->value = value;
    evt->source_module = module_id;

    switch (type) {
        case EVENT_THOUGHT: h->total_thoughts++; break;
        case EVENT_ACTION: h->total_actions++; break;
        case EVENT_LEARNED: h->total_learnings++; break;
        default: break;
    }
}

const char* history_get_recent(HistoryState* h, int count) {
    if (!h || h->event_count == 0) return NULL;
    static char result[256];
    result[0] = '\0';

    int actual_count = (count > h->event_count) ? h->event_count : count;
    int start_idx = (h->event_count - actual_count + MAX_HISTORY_EVENTS) % MAX_HISTORY_EVENTS;

    for (int i = 0; i < actual_count; i++) {
        int idx = (start_idx + i) % MAX_HISTORY_EVENTS;
        if (h->events[idx].description[0]) {
            if (i > 0) strcat(result, " | ");
            strcat(result, h->events[idx].description);
        }
    }
    return result;
}

void history_search(HistoryState* h, const char* keyword) {
    if (!h || !keyword) return;

    printf("[History] Search results for '%s':\n", keyword);
    for (int i = 0; i < h->event_count; i++) {
        if (strstr(h->events[i].description, keyword)) {
            printf("  - [%s] %s (value: %.2f)\n",
                   ctime(&h->events[i].timestamp),
                   h->events[i].description,
                   h->events[i].value);
        }
    }
}

float history_get_significance(HistoryState* h) {
    if (!h) return 0.0f;
    float significance = 0.0f;
    int count = 0;

    for (int i = 0; i < h->event_count; i++) {
        if (h->events[i].type == EVENT_LEARNED || h->events[i].type == EVENT_IMPROVEMENT) {
            significance += h->events[i].value;
            count++;
        }
    }

    return count > 0 ? significance / count : 0.0f;
}

void history_run(void* state) {
    HistoryState* h = (HistoryState*)state;
    SystemContext* ctx = agi_context();
    if (!h || !ctx) return;

    AIState* ai = ai_module_state();
    KnowledgeState* k = knowledge_module_state();
    BrainState* b = brain_module_state();

    if (ai && ai->training_iterations % 100 == 0 && ai->training_iterations > 0) {
        char desc[128];
        snprintf(desc, 128, "training_iteration_%d", ai->training_iterations);
        history_record(h, EVENT_IMPROVEMENT, desc, 1.0f - ai->total_error, 10);
    }

    if (k && k->fact_count > 0 && k->fact_count % 10 == 0) {
        char desc[128];
        snprintf(desc, 128, "knowledge_grew_to_%d", k->fact_count);
        history_record(h, EVENT_LEARNED, desc, (float)k->fact_count / MAX_FACTS, 3);
    }

    if (h->memory_strength > 0.1f) {
        h->memory_strength *= 0.9999f;
    }

    if (h->event_count > 10) {
        emit_action(ctx, 1, 0.05f, 98);
    }
}

void history_cleanup(void* state) {
    HistoryState* h = (HistoryState*)state;
    if (h) {
        printf("[History] Total events: %d, Thoughts: %ld, Actions: %ld, Learnings: %ld\n",
               h->event_count, h->total_thoughts, h->total_actions, h->total_learnings);
        printf("[History] Session duration: %ld seconds\n", (long)(time(NULL) - h->session_start));
    }
}

HistoryState* history_module_state(void) {
    return &history_state;
}

Module* history_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "history", &history_state, history_init, history_run, history_cleanup);
    }
    return &m;
}
