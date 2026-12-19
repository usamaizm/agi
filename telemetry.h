#ifndef TELEMETRY_H
#define TELEMETRY_H

#include "module.h"
#include "port.h"
#include <stdint.h>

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

/* Binary MSG_NOTIFY payload for telemetry_handle_message. */
typedef struct {
    char name[64];   /* nonempty, zero-padded */
    int64_t delta;   /* applied exactly; overflow rejects */
} TelemetryCounterMsg;

/* Real handler (dummy-handler tranche 8): MSG_NOTIFY
 * TelemetryCounterMsg applies a producer-reported counter delta
 * exactly. Unknown types, malformed payloads, a full table, and
 * overflowing deltas reject (-1) with state untouched. Names are
 * never truncated, so distinct names cannot silently collide. */
int telemetry_handle_message(const Message* msg);

TelemetryState* telemetry_module_state(void);
Module* telemetry_module(void);

#endif
