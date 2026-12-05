#ifndef TELEMETRY_H
#define TELEMETRY_H

#include "module.h"

#define TELEMETRY_MAX_COUNTERS 256

typedef struct {
    char name[64];
    long value;
} TelemetryCounter;

typedef struct {
    TelemetryCounter counters[TELEMETRY_MAX_COUNTERS];
    int counter_count;
} TelemetryState;

void telemetry_init(void* state);
void telemetry_run(void* state);
void telemetry_cleanup(void* state);

int telemetry_inc(TelemetryState* ts, const char* name, long delta);
long telemetry_get(TelemetryState* ts, const char* name);

TelemetryState* telemetry_module_state(void);
Module* telemetry_module(void);

#endif

