#ifndef TRACKING_H
#define TRACKING_H

#include "module.h"
#include "track.h"
#include <time.h>

#define MAX_TRACKING_SESSIONS 8

typedef struct {
    int session_id;
    char description[64];
    int item_count;
    time_t started_at;
    time_t ended_at;
    int is_active;
} TrackingSession;

typedef struct {
    TrackingSession sessions[MAX_TRACKING_SESSIONS];
    int session_count;
    int next_session_id;
    int total_tracked;
    int is_logging;
} TrackingState;

void tracking_init(void* state);
void tracking_run(void* state);
void tracking_cleanup(void* state);

int tracking_begin(TrackingState* ts, const char* description);
int tracking_end(TrackingState* ts, int session_id);
int tracking_summarize(TrackingState* ts, int session_id, char* out, int max_out);
int tracking_active_count(TrackingState* ts);

TrackingState* tracking_module_state(void);
Module* tracking_module(void);

#endif
