#ifndef TRACKING_H
#define TRACKING_H

#include "module.h"
#include "port.h"
#include "track.h"
#include <stdint.h>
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

/* Begins exactly: an empty/over-long description and a
 * full table reject (-1) instead of truncating into a
 * collision. The start time is the real current time;
 * logging is not invented. */
int tracking_begin(TrackingState* ts, const char* description);
/* Active sessions only; stamps the real current time. */
int tracking_end(TrackingState* ts, int session_id);
int tracking_summarize(TrackingState* ts, int session_id, char* out, int max_out);
int tracking_active_count(TrackingState* ts);

/* Binary MSG_NOTIFY payload for tracking_handle_message:
 * one producer-reported session, appended exactly;
 * activity and logging are the producer's assertions
 * only and times are recorded as reported (0 =
 * unreported; an active session has no end time). */
typedef struct {
    int32_t session_id;       /* > 0 */
    char description[64];     /* nonempty, zero-padded */
    int32_t item_count;       /* >= 0 */
    int64_t started_at;       /* >= 0, as reported */
    int64_t ended_at;         /* 0 or >= started_at */
    int32_t is_active;        /* exactly 0/1 */
    int32_t is_logging;       /* exactly 0/1 */
} TrackingReportMsg;

/* Real handler (dummy-handler tranche 24): MSG_NOTIFY
 * TrackingReportMsg appends the producer-reported
 * session exactly and begins/ends nothing. Unknown
 * types and malformed payloads reject (-1) with state
 * untouched. */
int tracking_handle_message(const Message* msg);

TrackingState* tracking_module_state(void);
Module* tracking_module(void);

#endif
