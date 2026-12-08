#ifndef TRACK_H
#define TRACK_H

#include "module.h"
#include <time.h>

#define MAX_TRACKED_ITEMS 32
#define MAX_TRACK_LABEL 48

typedef struct {
    char label[MAX_TRACK_LABEL];
    int value;
    time_t timestamp;
    int is_active;
} TrackedItem;

typedef struct {
    TrackedItem items[MAX_TRACKED_ITEMS];
    int item_count;
    int tracking_id;
    time_t last_update;
} TrackState;

void track_init(void* state);
void track_run(void* state);
void track_cleanup(void* state);

int track_start(TrackState* ts, const char* label, int initial_value);
int track_update(TrackState* ts, int id, int new_value);
int track_stop(TrackState* ts, int id);
TrackedItem* track_get(TrackState* ts, int id);
int track_count(TrackState* ts);

TrackState* track_module_state(void);
Module* track_module(void);

#endif
