#ifndef WATCHDOG_MONITOR_H
#define WATCHDOG_MONITOR_H

/*
 * watchdog_monitor.h — liveness watches over named components.
 *
 * Silence is the alarm: each registered watch expects a heartbeat at
 * least every interval_ms. watchdog_monitor_check(now) transitions
 * watches whose deadline has passed to EXPIRED, counting each expiry
 * episode exactly once (latched until the next heartbeat revives the
 * watch). This is the nervous system's deadlock/runaway detector:
 * a lane, module, or external producer that stops beating becomes
 * visible as data, not as a hang nobody notices.
 *
 * Time is caller-supplied (monotonic ms); the module reads no clock
 * and fabricates no heartbeats. A watch that has never beaten is
 * UNKNOWN, never assumed alive. Backwards timestamps, non-positive
 * intervals, and unknown names fail closed with state untouched.
 * Expiry records the fact; restarting anything is the caller's
 * decision, never this module's.
 */

#include "module.h"
#include "port.h"
#include <stdint.h>

#define WATCHDOG_MONITOR_MAX_WATCHES 32
#define WATCHDOG_MONITOR_NAME_MAX 32

typedef enum {
    WATCHDOG_MONITOR_UNKNOWN = 0, /* registered, never beaten */
    WATCHDOG_MONITOR_ALIVE,
    WATCHDOG_MONITOR_EXPIRED
} WatchdogMonitorStatus;

typedef struct {
    char name[WATCHDOG_MONITOR_NAME_MAX];
    int active;
    int64_t interval_ms;
    int64_t registered_ms;
    int64_t last_beat_ms;
    int64_t beats;
    int64_t expiry_episodes;
    WatchdogMonitorStatus status;
} WatchdogMonitorWatch;

typedef struct {
    WatchdogMonitorWatch watches[WATCHDOG_MONITOR_MAX_WATCHES];
    int count;
    int alive_count;
    int expired_count;
    int unknown_count;
    int64_t total_beats;
    int64_t total_expiry_episodes;
    int64_t last_check_ms;
} WatchdogMonitorState;

void watchdog_monitor_init(void* state);
void watchdog_monitor_run(void* state);
void watchdog_monitor_cleanup(void* state);

/* Register (or re-register, resetting to UNKNOWN) a watch expecting
 * a heartbeat every interval_ms (> 0). Returns 0, or -1 on invalid
 * input / full table. */
int watchdog_monitor_register(WatchdogMonitorState* state, const char* name,
                              int64_t interval_ms, int64_t now_ms);

/* Record a heartbeat. Revives an EXPIRED watch to ALIVE. Timestamps
 * must not go backwards for a watch. Returns 0, or -1 untouched. */
int watchdog_monitor_beat(WatchdogMonitorState* state, const char* name,
                          int64_t now_ms);

/* Evaluate all watches at now_ms: ALIVE/UNKNOWN watches past their
 * deadline (last beat, or registration if never beaten, plus
 * interval) become EXPIRED, one episode counted per transition.
 * Returns the number of watches expired after the check, or -1 when
 * now_ms goes backwards from the previous check. */
int watchdog_monitor_check(WatchdogMonitorState* state, int64_t now_ms);

/* Look up one watch; NULL when unknown/invalid. */
const WatchdogMonitorWatch* watchdog_monitor_find(
    const WatchdogMonitorState* state, const char* name);

/* Milliseconds until the deadline at now_ms; negative when already
 * past it, INT64_MIN when unknown. Never-beaten watches measure
 * from registration. */
int64_t watchdog_monitor_time_to_deadline_ms(
    const WatchdogMonitorState* state, const char* name, int64_t now_ms);

/* Binary MSG_NOTIFY command payload: REGISTER / BEAT / CHECK with
 * caller-supplied timestamps. Remote-origin and malformed payloads
 * reject (-1) untouched. */
#define WATCHDOG_MONITOR_MAGIC 0x57415443u /* "WATC" */
typedef enum {
    WATCHDOG_MONITOR_OP_REGISTER = 1,
    WATCHDOG_MONITOR_OP_BEAT = 2,
    WATCHDOG_MONITOR_OP_CHECK = 3
} WatchdogMonitorOp;

typedef struct {
    uint32_t magic;
    int32_t op;
    char name[WATCHDOG_MONITOR_NAME_MAX];
    int64_t interval_ms;
    int64_t now_ms;
} WatchdogMonitorCommandMsg;

int watchdog_monitor_handle_message(const Message* msg);

WatchdogMonitorState* watchdog_monitor_module_state(void);
Module* watchdog_monitor_module(void);

#endif
