#ifndef CLOCK_H
#define CLOCK_H

/*
 * clock.h — the one monotonic time source.
 *
 * Every temporal mechanism in the design (neuron decay, synapse STDP
 * timing, timer deadlines, PID dt, watchdog timeouts) needs monotonic
 * time that never goes backward. Before this module, code called
 * time(NULL) (wall clock, second resolution) or clock() (CPU time)
 * ad hoc. New code calls clock_now_ms/us/ns instead; existing call
 * sites migrate as touched (evolution research §12/§16.2).
 *
 * clock is a utility module: it registers like every other module (so
 * PORT_CLOCK exists), but its API is direct-call — time is the one
 * thing that must not go through a message queue.
 *
 * Backend: clock_gettime(CLOCK_MONOTONIC) on POSIX,
 * QueryPerformanceCounter on Windows, timespec_get(TIME_UTC) as a
 * last-resort fallback. The fallback is wall clock, not monotonic;
 * clock_is_monotonic() returns 0 in that case so callers can tell.
 * See arch_clock_backend().
 */

#include "module.h"

typedef struct {
    long init_ms;          /* clock_now_ms() at init */
    long last_now_ms;      /* most recent clock_now_ms() observed by run() */
    long resolution_ns;    /* measured minimum positive delta at init */
    long call_count;       /* direct-call count (bookkeeping only) */
} ClockState;

void clock_init(void* state);
void clock_run(void* state);
void clock_cleanup(void* state);

long clock_now_ms(void);
long clock_now_us(void);
long clock_now_ns(void);
long clock_elapsed_ms(long since_ms);   /* now - since, clamped >= 0 */
int clock_is_monotonic(void);

ClockState* clock_module_state(void);
Module* clock_module(void);

#endif
