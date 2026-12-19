#ifndef TRACK_H
#define TRACK_H

#include "module.h"
#include "port.h"
#include <stdint.h>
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

/* Starts tracking exactly: an empty/over-long label, a
 * duplicate label, and a full table reject (-1) instead
 * of truncating into a collision. The timestamp is the
 * real current time; the returned id is the item's
 * 1-based position. */
int track_start(TrackState* ts, const char* label, int initial_value);
/* Active items only; stamps the real current time. */
int track_update(TrackState* ts, int id, int new_value);
int track_stop(TrackState* ts, int id);
TrackedItem* track_get(TrackState* ts, int id);
int track_count(TrackState* ts);

/* Binary MSG_NOTIFY payload for track_handle_message:
 * one producer-reported tracked item, appended exactly;
 * activity is the producer's assertion only and the
 * timestamp is recorded as reported (0 = unreported). */
typedef struct {
    char label[MAX_TRACK_LABEL]; /* nonempty, zero-padded */
    int32_t value;
    int64_t timestamp;           /* >= 0, as reported */
    int32_t is_active;           /* exactly 0/1 */
} TrackReportMsg;

/* Real handler (dummy-handler tranche 24): MSG_NOTIFY
 * TrackReportMsg appends the producer-reported item
 * exactly and starts nothing. Unknown types and
 * malformed payloads reject (-1) with state untouched. */
int track_handle_message(const Message* msg);

TrackState* track_module_state(void);
Module* track_module(void);

#endif
