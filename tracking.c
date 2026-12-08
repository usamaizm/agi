#include "tracking.h"
#include <string.h>
#include <inttypes.h>
#include <stdio.h>
#include <time.h>

void tracking_init(void* state) {
    TrackingState* ts = (TrackingState*)state;
    ts->session_count = 0;
    ts->next_session_id = 0;
    ts->total_tracked = 0;
    ts->is_logging = 1;
    for (int i = 0; i < MAX_TRACKING_SESSIONS; i++) {
        ts->sessions[i].is_active = 0;
    }
}

void tracking_run(void* state) {
    TrackingState* ts = (TrackingState*)state;
    int active = 0;
    for (int i = 0; i < ts->session_count; i++) {
        if (ts->sessions[i].is_active) active++;
    }
    printf("[tracking] %d sessions (%d active), %d items tracked\n",
           ts->session_count, active, ts->total_tracked);
}

void tracking_cleanup(void* state) {
    (void)state;
}

int tracking_begin(TrackingState* ts, const char* description) {
    if (!ts || !description || ts->session_count >= MAX_TRACKING_SESSIONS) return -1;

    ts->next_session_id++;
    TrackingSession* s = &ts->sessions[ts->session_count++];
    s->session_id = ts->next_session_id;
    s->item_count = 0;
    s->started_at = time(NULL);
    s->ended_at = 0;
    s->is_active = 1;
    strncpy(s->description, description, sizeof(s->description) - 1);
    s->description[sizeof(s->description) - 1] = '\0';
    return s->session_id;
}

int tracking_end(TrackingState* ts, int session_id) {
    if (!ts || session_id <= 0) return -1;
    for (int i = 0; i < ts->session_count; i++) {
        if (ts->sessions[i].session_id == session_id && ts->sessions[i].is_active) {
            ts->sessions[i].is_active = 0;
            ts->sessions[i].ended_at = time(NULL);
            return 0;
        }
    }
    return -1;
}

int tracking_summarize(TrackingState* ts, int session_id, char* out, int max_out) {
    if (!ts || !out || max_out <= 0) return -1;
    for (int i = 0; i < ts->session_count; i++) {
        if (ts->sessions[i].session_id == session_id) {
            TrackingSession* s = &ts->sessions[i];
            time_t duration = s->ended_at > s->started_at ? s->ended_at - s->started_at : 0;
            return snprintf(out, max_out, "session %d: '%s' %" PRIdMAX "s items=%d %s",
                            s->session_id, s->description, (intmax_t)duration, s->item_count,
                            s->is_active ? "ACTIVE" : "DONE");
        }
    }
    return -1;
}

int tracking_active_count(TrackingState* ts) {
    if (!ts) return 0;
    int count = 0;
    for (int i = 0; i < ts->session_count; i++) {
        if (ts->sessions[i].is_active) count++;
    }
    return count;
}

static TrackingState state = {0};

TrackingState* tracking_module_state(void) {
    return &state;
}

Module* tracking_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "tracking", &state, tracking_init, tracking_run, tracking_cleanup);
    }
    return &m;
}
