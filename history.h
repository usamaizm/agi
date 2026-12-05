#ifndef HISTORY_H
#define HISTORY_H

#include "module.h"
#include <time.h>

#define MAX_HISTORY_EVENTS 128
#define MAX_CONTEXT_LENGTH 16

typedef enum {
    EVENT_THOUGHT,
    EVENT_ACTION,
    EVENT_LEARNED,
    EVENT_GOAL,
    EVENT_EMOTION,
    EVENT_DECISION,
    EVENT_ERROR,
    EVENT_IMPROVEMENT
} EventType;

typedef struct {
    time_t timestamp;
    EventType type;
    char description[128];
    float value;
    int source_module;
} HistoryEvent;

typedef struct {
    HistoryEvent events[MAX_HISTORY_EVENTS];
    int event_count;
    int current_index;
    long total_thoughts;
    long total_actions;
    long total_learnings;
    time_t session_start;
    float memory_strength;
} HistoryState;

void history_init(void* state);
void history_run(void* state);
void history_cleanup(void* state);

void history_record(HistoryState* h, EventType type, const char* description, float value, int module_id);
const char* history_get_recent(HistoryState* h, int count);
void history_search(HistoryState* h, const char* keyword);
float history_get_significance(HistoryState* h);

HistoryState* history_module_state(void);
Module* history_module(void);

#endif
