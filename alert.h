#ifndef ALERT_H
#define ALERT_H

#include "module.h"
#include "port.h"
#include <time.h>

typedef struct {
    float level;
    float arousal;
    float readiness;
    float vigilance;
    time_t last_alert_time;
    int is_awake;
} AlertState;

void alert_init(void* state);
void alert_run(void* state);
void alert_cleanup(void* state);

/* Levels are producer-reported only: wake/sleep toggle
 * is_awake, stimulate stamps last_alert_time, and none of
 * them invents or drifts a level. */
void alert_wake(AlertState* a);
void alert_sleep(AlertState* a);
void alert_stimulate(AlertState* a, float intensity);
float alert_get_level(AlertState* a);

/* Binary MSG_NOTIFY payload for alert_handle_message. */
typedef struct {
    float level;     /* finite, 0..1, producer-reported */
    float arousal;   /* finite, 0..1, producer-reported */
    float readiness; /* finite, 0..1, producer-reported */
    float vigilance; /* finite, 0..1, producer-reported */
    int32_t is_awake; /* exactly 0 or 1 */
    int64_t last_alert_time; /* >= 0, producer-reported seconds */
} AlertReportMsg;

/* Real handler (dummy-handler tranche 15): MSG_NOTIFY
 * AlertReportMsg records the producer-reported alert state
 * exactly. Unknown types and malformed payloads reject (-1)
 * with state untouched. */
int alert_handle_message(const Message* msg);

AlertState* alert_module_state(void);
Module* alert_module(void);

#endif
