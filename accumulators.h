#ifndef ACCUMULATORS_H
#define ACCUMULATORS_H

/*
 * accumulators.h — named regulated variables, watchdogs, thresholds.
 *
 * Evolution research §16.7: the homeostatic layer. Each accumulator
 * is a named value with a setpoint it relaxes toward (exponential
 * leak, applied lazily on read — no background thread), hard
 * [min,max] clamps, and an error signal (setpoint - value) for PID
 * control. Watchdogs turn silence into an alarm: feed an accumulator
 * or it sends MSG_ERROR. Thresholds notify once on upward crossing
 * and re-arm below.
 *
 * Leak semantics: an unfed accumulator relaxes toward its setpoint
 * (setpoint 0 gives classic decay-to-zero). Initial value = setpoint.
 *
 * This module absorbs the scattered counter patterns (SystemContext
 * reward buffer, nervous_system_signal_load, meta.c priority
 * accumulation) as they are next touched; new code uses accumulators.
 * Values are only ever what callers measured and added — this module
 * fabricates nothing.
 *
 * accumulator_add() on an unknown name reports AGI_ERR_NOT_FOUND
 * (loud, not silent). accumulator_get() on an unknown name reports
 * and returns 0.0f.
 */

#include "module.h"
#include "error.h"
#include "port.h"
#include <stdint.h>

#define ACCUMULATOR_MAX 64
#define ACCUMULATOR_NAME_MAX 32

typedef struct {
    char name[ACCUMULATOR_NAME_MAX];
    int active;
    float value;
    float setpoint;
    float leak_per_ms;     /* relax toward setpoint: v += (sp-v)*(1-exp(-leak*dt)) */
    float min;
    float max;
    float max_add;         /* per-call flood guard; 0 = unlimited */
    int64_t last_update_ms;
    int64_t last_fed_ms;
    /* PID state */
    float integral;
    float prev_error;
    int64_t prev_pid_ms;
    /* watchdog */
    int64_t watchdog_timeout_ms;   /* 0 = disabled */
    int watchdog_port;
    int watchdog_fired;         /* latched until fed again */
    /* threshold */
    float threshold;
    int threshold_port;         /* -1 = disabled */
    int threshold_armed;
} Accumulator;

typedef struct {
    Accumulator items[ACCUMULATOR_MAX];
    int count;
    long watchdog_alerts;
    long threshold_alerts;
} AccumulatorsState;

void accumulators_init(void* state);
void accumulators_run(void* state);
void accumulators_cleanup(void* state);

agi_status accumulator_create(const char* name, float setpoint, float leak_per_ms, float min, float max);
agi_status accumulator_set_max_add(const char* name, float max_add);
void accumulator_add(const char* name, float delta);
float accumulator_get(const char* name);
float accumulator_error(const char* name);
float accumulator_pid(const char* name, float kp, float ki, float kd, int64_t now_ms);
agi_status accumulator_watchdog(const char* name, int64_t timeout_ms, int port);
agi_status accumulator_on_threshold(const char* name, float threshold, int port);
Accumulator* accumulator_find(const char* name);

/* Binary MSG_NOTIFY payload: a totals-only assertion
 * against the live homeostatic table. Every field must
 * match current state exactly; a report claiming
 * different totals rejects untouched, and validating
 * never applies leak. No value is ever accepted by
 * message: creating, feeding, and arming stay the
 * explicit accumulator_* paths. */
typedef struct {
    int64_t count;
    int64_t active_count;
    int64_t watchdog_alerts;
    int64_t threshold_alerts;
} AccumulatorsReportMsg;

/* Real handler (dummy-handler tranche 43): MSG_NOTIFY
 * AccumulatorsReportMsg validates the producer-reported
 * totals. Unknown types and malformed payloads reject
 * (-1) with state untouched. */
#define ACCUMULATORS_CMD_MAGIC 0x41434331u
typedef enum { ACCUMULATORS_CMD_CREATE=1, ACCUMULATORS_CMD_ADD=2 } AccumulatorsCmdOp;
typedef struct { uint32_t magic; int32_t op; char name[ACCUMULATOR_NAME_MAX]; float setpoint; float leak_per_ms; float min; float max; float delta; } AccumulatorsCmdMsg;
/* MSG_REQUEST command payload (handler tranche 1): typed, magic-checked,
 * fail-closed; invokes the real API, state untouched on reject.
 * MSG_NOTIFY report-sync above is retained as consistency check. */
int accumulators_handle_message(const Message* msg);

AccumulatorsState* accumulators_module_state(void);
Module* accumulators_module(void);

#endif
