#include "track.h"
#include "memory_safety.h"
#include <string.h>

static TrackState track_state = {0};

static int track_padded_label(const char* field, size_t size) {
    size_t i = 0;
    while (i < size && field[i] != '\0') i++;
    if (i == size || i == 0) return 0;
    for (i++; i < size; i++) {
        if (field[i] != '\0') return 0;
    }
    return 1;
}

static int track_count_valid(const TrackState* ts) {
    return ts->item_count >= 0 &&
           ts->item_count <= MAX_TRACKED_ITEMS;
}

static int track_label_taken(const TrackState* ts, const char* label) {
    for (int i = 0; i < ts->item_count; i++) {
        if (strcmp(ts->items[i].label, label) == 0) return 1;
    }
    return 0;
}

void track_init(void* state_ptr) {
    TrackState* ts = (TrackState*)state_ptr;
    if (ts) memset(ts, 0, sizeof(*ts));
}

void track_run(void* state_ptr) {
    /* Ticking updates nothing and prints nothing. */
    (void)state_ptr;
}

void track_cleanup(void* state_ptr) {
    TrackState* ts = (TrackState*)state_ptr;
    if (ts) memset(ts, 0, sizeof(*ts));
}

int track_start(TrackState* ts, const char* label, int initial_value) {
    if (!ts || !label || label[0] == '\0' ||
        strlen(label) >= MAX_TRACK_LABEL ||
        !track_count_valid(ts) ||
        ts->item_count >= MAX_TRACKED_ITEMS ||
        track_label_taken(ts, label)) {
        return -1;
    }
    TrackedItem* item = &ts->items[ts->item_count];
    memset(item, 0, sizeof(*item));
    safe_strcpy(item->label, label, sizeof(item->label));
    item->value = initial_value;
    item->timestamp = time(NULL);
    item->is_active = 1;
    ts->item_count++;
    ts->tracking_id = ts->item_count;
    ts->last_update = item->timestamp;
    return ts->tracking_id;
}

int track_update(TrackState* ts, int id, int new_value) {
    if (!ts || !track_count_valid(ts) ||
        id <= 0 || id > ts->item_count ||
        !ts->items[id - 1].is_active) {
        return -1;
    }
    ts->items[id - 1].value = new_value;
    ts->items[id - 1].timestamp = time(NULL);
    ts->last_update = ts->items[id - 1].timestamp;
    return 0;
}

int track_stop(TrackState* ts, int id) {
    if (!ts || !track_count_valid(ts) ||
        id <= 0 || id > ts->item_count ||
        !ts->items[id - 1].is_active) {
        return -1;
    }
    ts->items[id - 1].is_active = 0;
    return 0;
}

TrackedItem* track_get(TrackState* ts, int id) {
    if (!ts || !track_count_valid(ts) ||
        id <= 0 || id > ts->item_count) {
        return NULL;
    }
    return &ts->items[id - 1];
}

int track_count(TrackState* ts) {
    return ts && track_count_valid(ts) ? ts->item_count : 0;
}

int track_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(TrackReportMsg)) {
        return -1;
    }
    TrackReportMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    if (!track_padded_label(payload.label, sizeof(payload.label)) ||
        payload.timestamp < 0 ||
        (payload.is_active != 0 && payload.is_active != 1) ||
        !track_count_valid(&track_state) ||
        track_state.item_count >= MAX_TRACKED_ITEMS ||
        track_label_taken(&track_state, payload.label)) {
        return -1;
    }
    TrackedItem* item = &track_state.items[track_state.item_count];
    memset(item, 0, sizeof(*item));
    safe_strcpy(item->label, payload.label, sizeof(item->label));
    item->value = payload.value;
    item->timestamp = (time_t)payload.timestamp;
    item->is_active = payload.is_active;
    track_state.item_count++;
    track_state.tracking_id = track_state.item_count;
    track_state.last_update = item->timestamp;
    return 0;
}

TrackState* track_module_state(void) {
    return &track_state;
}

Module* track_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "track", &track_state, track_init, track_run, track_cleanup);
    }
    return &m;
}
