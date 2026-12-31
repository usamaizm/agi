#include "tracking.h"
#include "memory_safety.h"
#include <inttypes.h>
#include <limits.h>
#include <stdio.h>
#include <string.h>

static TrackingState state = {0};

static int tracking_padded_description(const char* field, size_t size) {
    size_t i = 0;
    while (i < size && field[i] != '\0') i++;
    if (i == size || i == 0) return 0;
    for (i++; i < size; i++) {
        if (field[i] != '\0') return 0;
    }
    return 1;
}

static int tracking_count_valid(const TrackingState* ts) {
    return ts->session_count >= 0 &&
           ts->session_count <= MAX_TRACKING_SESSIONS;
}

static void tracking_recount(TrackingState* ts) {
    long total = 0;
    for (int i = 0; i < ts->session_count; i++) {
        total += ts->sessions[i].item_count;
    }
    ts->total_tracked = total > INT_MAX ? INT_MAX : (int)total;
}

void tracking_init(void* state_ptr) {
    TrackingState* ts = (TrackingState*)state_ptr;
    if (ts) {
        memset(ts, 0, sizeof(*ts));
        ts->next_session_id = 1;
    }
}

void tracking_run(void* state_ptr) {
    /* The derived total is exact on append; ticking only
     * recomputes the same exact value, begins/ends
     * nothing, and prints nothing. */
    TrackingState* ts = (TrackingState*)state_ptr;
    if (ts && tracking_count_valid(ts)) tracking_recount(ts);
}

void tracking_cleanup(void* state_ptr) {
    TrackingState* ts = (TrackingState*)state_ptr;
    if (ts) memset(ts, 0, sizeof(*ts));
}

int tracking_begin(TrackingState* ts, const char* description) {
    if (!ts || !description || description[0] == '\0' ||
        strlen(description) >= sizeof(ts->sessions[0].description) ||
        !tracking_count_valid(ts) ||
        ts->session_count >= MAX_TRACKING_SESSIONS ||
        ts->next_session_id <= 0 ||
        ts->next_session_id >= INT_MAX) {
        return -1;
    }
    TrackingSession* s = &ts->sessions[ts->session_count];
    memset(s, 0, sizeof(*s));
    s->session_id = ts->next_session_id++;
    safe_strcpy(s->description, description, sizeof(s->description));
    s->started_at = time(NULL);
    s->is_active = 1;
    ts->session_count++;
    tracking_recount(ts);
    return s->session_id;
}

int tracking_end(TrackingState* ts, int session_id) {
    if (!ts || !tracking_count_valid(ts) || session_id <= 0) {
        return -1;
    }
    for (int i = 0; i < ts->session_count; i++) {
        if (ts->sessions[i].session_id == session_id &&
            ts->sessions[i].is_active) {
            ts->sessions[i].is_active = 0;
            ts->sessions[i].ended_at = time(NULL);
            return 0;
        }
    }
    return -1;
}

int tracking_summarize(TrackingState* ts, int session_id,
                       char* out, int max_out) {
    if (!ts || !tracking_count_valid(ts) ||
        !out || max_out <= 0 || session_id <= 0) {
        return -1;
    }
    for (int i = 0; i < ts->session_count; i++) {
        if (ts->sessions[i].session_id == session_id) {
            TrackingSession* s = &ts->sessions[i];
            time_t duration = s->ended_at > s->started_at
                                  ? s->ended_at - s->started_at
                                  : 0;
            return snprintf(out, (size_t)max_out,
                            "session %d: '%s' %" PRIdMAX "s items=%d %s",
                            s->session_id, s->description,
                            (intmax_t)duration, s->item_count,
                            s->is_active ? "ACTIVE" : "DONE");
        }
    }
    return -1;
}

int tracking_active_count(TrackingState* ts) {
    if (!ts || !tracking_count_valid(ts)) return 0;
    int count = 0;
    for (int i = 0; i < ts->session_count; i++) {
        if (ts->sessions[i].is_active) count++;
    }
    return count;
}

int tracking_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(TrackingReportMsg)) {
        return -1;
    }
    TrackingReportMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    if (payload.session_id <= 0 || payload.session_id >= INT_MAX ||
        !tracking_padded_description(payload.description,
                                     sizeof(payload.description)) ||
        payload.item_count < 0 ||
        payload.started_at < 0 || payload.ended_at < 0 ||
        (payload.ended_at != 0 &&
         payload.ended_at < payload.started_at) ||
        (payload.is_active != 0 && payload.is_active != 1) ||
        (payload.is_active && payload.ended_at != 0) ||
        (payload.is_logging != 0 && payload.is_logging != 1) ||
        !tracking_count_valid(&state) ||
        state.session_count >= MAX_TRACKING_SESSIONS) {
        return -1;
    }
    long total = payload.item_count;
    for (int i = 0; i < state.session_count; i++) {
        if (state.sessions[i].session_id == payload.session_id) {
            return -1;
        }
        total += state.sessions[i].item_count;
        if (total > INT_MAX) return -1;
    }
    TrackingSession* s = &state.sessions[state.session_count];
    memset(s, 0, sizeof(*s));
    s->session_id = payload.session_id;
    safe_strcpy(s->description, payload.description, sizeof(s->description));
    s->item_count = payload.item_count;
    s->started_at = (time_t)payload.started_at;
    s->ended_at = (time_t)payload.ended_at;
    s->is_active = payload.is_active;
    state.session_count++;
    if (payload.session_id >= state.next_session_id) {
        state.next_session_id = payload.session_id + 1;
    }
    state.is_logging = payload.is_logging;
    tracking_recount(&state);
    return 0;
}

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
