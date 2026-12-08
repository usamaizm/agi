#ifndef ALERT_H
#define ALERT_H

#include "module.h"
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

void alert_wake(AlertState* a);
void alert_sleep(AlertState* a);
void alert_stimulate(AlertState* a, float intensity);
float alert_get_level(AlertState* a);

AlertState* alert_module_state(void);
Module* alert_module(void);

#endif