#ifndef HISTORY_H
#define HISTORY_H

#include "module.h"
#include "port.h"
#include <stdint.h>
#include <time.h>

#define MAX_HISTORY_EVENTS 128
#define MAX_CONTEXT_LENGTH 16
#define HISTORY_TEXT_MAX 128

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
    char description[HISTORY_TEXT_MAX];
    float value;
    int source_module;
} HistoryEvent;

typedef struct {
    HistoryEvent events[MAX_HISTORY_EVENTS];
    int event_count;
    int current_index;        /* == event_count: append position */
    long total_thoughts;
    long total_actions;
    long total_learnings;
    time_t session_start;
    float memory_strength;    /* 0 = unmeasured; never decayed by tick */
} HistoryState;

void history_init(void* state);
void history_run(void* state);
void history_cleanup(void* state);

/* Append one event exactly, stamped with the real wall time.
 * Invalid type, empty or over-long description, non-finite
 * value, negative module id, and a full table record nothing
 * instead of truncating or evicting the oldest event. */
void history_record(HistoryState* h, EventType type, const char* description, float value, int module_id);
const char* history_get_recent(HistoryState* h, int count);
void history_search(HistoryState* h, const char* keyword);
float history_get_significance(HistoryState* h);

/* Binary MSG_NOTIFY payload for history_handle_message. */
typedef struct {
    int64_t timestamp;                    /* >= 0, as reported */
    int type;                             /* EventType 0..7 */
    float value;                          /* finite, as reported */
    int source_module;                    /* >= 0, as reported */
    char description[HISTORY_TEXT_MAX];   /* nonempty, NUL-terminated,
                                             zero padding after NUL */
} HistoryEventMsg;

/* Real handler (dummy-handler tranche 12): MSG_NOTIFY
 * HistoryEventMsg appends the event exactly; counts are exact
 * on append and a full table rejects without eviction.
 * Unknown types and malformed payloads reject (-1) with state
 * untouched. */
#define HISTORY_CMD_MAGIC 0x48495331u
typedef enum { HISTORY_CMD_RECORD=1, HISTORY_CMD_SEARCH=2, HISTORY_CMD_SIGNIFICANCE=3 } HistoryCmdOp;
typedef struct { uint32_t magic; int32_t op; int32_t type; float value; int32_t source_module; char text[HISTORY_TEXT_MAX]; } HistoryCmdMsg;
/* MSG_REQUEST (handler tranche 4): RECORD appends via history_record
 * path; SEARCH 0 only on a match; SIGNIFICANCE 0 only when learned/
 * improvement events exist. Fail-closed. */
int history_handle_message(const Message* msg);

HistoryState* history_module_state(void);
Module* history_module(void);

#endif
