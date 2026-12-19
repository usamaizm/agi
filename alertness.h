#ifndef ALERTNESS_H
#define ALERTNESS_H

#include "module.h"
#include "port.h"
#include <time.h>

#define MAX_ALERTNESS_HISTORY 32
#define ALERTNESS_MIN 0.0f
#define ALERTNESS_MAX 1.0f

typedef struct {
    float level;
    float sustained_focus;
    float distractibility;
    float vigilance;
    time_t timestamp;
} AlertnessSnapshot;

typedef struct {
    AlertnessSnapshot history[MAX_ALERTNESS_HISTORY];
    int history_count;
    float current_level;
    float baseline;
    float fatigue;
    time_t last_update;
    int sustained_cycles;
} AlertnessState;

void alertness_init(void* state);
void alertness_run(void* state);
void alertness_cleanup(void* state);

/* Levels are producer-reported only: stimulate validates and
 * changes nothing, rest clears fatigue/cycles only. */
void alertness_stimulate(AlertnessState* a, float amount);
void alertness_rest(AlertnessState* a);
float alertness_get_level(AlertnessState* a);
float alertness_get_focus(AlertnessState* a);
int alertness_is_alert(AlertnessState* a);

/* Binary MSG_NOTIFY payload for alertness_handle_message. */
typedef struct {
    float level;           /* finite, 0..1, producer-reported */
    float sustained_focus; /* finite, 0..1, producer-reported */
    float distractibility; /* finite, 0..1, producer-reported */
    float vigilance;       /* finite, 0..1, producer-reported */
    int64_t timestamp;     /* >= 0, producer-reported seconds */
} AlertnessSnapshotMsg;

/* Real handler (dummy-handler tranche 15): MSG_NOTIFY
 * AlertnessSnapshotMsg appends one producer-reported snapshot
 * exactly and sets current_level/last_update from it;
 * baseline, fatigue, and sustained_cycles are untouched. A
 * full history rejects instead of silently stopping. Unknown
 * types and malformed payloads reject (-1) with state
 * untouched. */
int alertness_handle_message(const Message* msg);

AlertnessState* alertness_module_state(void);
Module* alertness_module(void);

#endif
