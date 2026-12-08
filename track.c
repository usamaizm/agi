#include "track.h"
#include <string.h>
#include <stdio.h>
#include <time.h>

void track_init(void* state) {
    TrackState* ts = (TrackState*)state;
    ts->item_count = 0;
    ts->tracking_id = 0;
    ts->last_update = 0;
    for (int i = 0; i < MAX_TRACKED_ITEMS; i++) {
        ts->items[i].is_active = 0;
    }
}

void track_run(void* state) {
    TrackState* ts = (TrackState*)state;
    int active = 0;
    for (int i = 0; i < ts->item_count; i++) {
        if (ts->items[i].is_active) active++;
    }
    printf("[track] %d items (%d active)\n", ts->item_count, active);
}

void track_cleanup(void* state) {
    (void)state;
}

int track_start(TrackState* ts, const char* label, int initial_value) {
    if (!ts || !label || ts->item_count >= MAX_TRACKED_ITEMS) return -1;

    ts->tracking_id++;
    TrackedItem* item = &ts->items[ts->item_count++];
    strncpy(item->label, label, MAX_TRACK_LABEL - 1);
    item->label[MAX_TRACK_LABEL - 1] = '\0';
    item->value = initial_value;
    item->timestamp = time(NULL);
    item->is_active = 1;
    ts->last_update = item->timestamp;
    return ts->tracking_id;
}

int track_update(TrackState* ts, int id, int new_value) {
    if (!ts || id <= 0) return -1;
    for (int i = 0; i < ts->item_count; i++) {
        if (i + 1 == id && ts->items[i].is_active) {
            ts->items[i].value = new_value;
            ts->items[i].timestamp = time(NULL);
            ts->last_update = ts->items[i].timestamp;
            return 0;
        }
    }
    return -1;
}

int track_stop(TrackState* ts, int id) {
    if (!ts || id <= 0) return -1;
    for (int i = 0; i < ts->item_count; i++) {
        if (i + 1 == id && ts->items[i].is_active) {
            ts->items[i].is_active = 0;
            return 0;
        }
    }
    return -1;
}

TrackedItem* track_get(TrackState* ts, int id) {
    if (!ts || id <= 0 || id > ts->item_count) return NULL;
    return &ts->items[id - 1];
}

int track_count(TrackState* ts) {
    return ts ? ts->item_count : 0;
}

static TrackState track_state = {0};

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
