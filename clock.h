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
#include "port.h"
#include <stdint.h>

typedef struct {
    int64_t init_ms;          /* clock_now_ms() at init */
    int64_t last_now_ms;      /* most recent clock_now_ms() observed by run() */
    int64_t resolution_ns;    /* measured minimum positive delta at init */
    uint64_t call_count;       /* direct-call count (bookkeeping only) */
} ClockState;

void clock_init(void* state);
void clock_run(void* state);
void clock_cleanup(void* state);

int64_t clock_now_ms(void);
int64_t clock_now_us(void);
int64_t clock_now_ns(void);
int64_t clock_elapsed_ms(int64_t since_ms);   /* now - since, clamped >= 0 */
int clock_is_monotonic(void);

/* Binary MSG_NOTIFY payload for clock_handle_message. */
typedef struct {
    int reserved;   /* must be 0 */
} ClockSampleMsg;

/* Real handler (dummy-handler tranche 12): MSG_NOTIFY
 * ClockSampleMsg samples the monotonic clock into last_now_ms
 * exactly and sends nothing; the direct-call API above remains
 * the time source. Unknown types and malformed payloads reject
 * (-1) with state untouched. */
int clock_handle_message(const Message* msg);

/* Handler tranche 8: typed MSG_REQUEST commands. SAMPLE records
 * the monotonic now into last_now_ms exactly; QUERY_MONOTONIC
 * returns 0 only when the backend is monotonic (abstains -1 on
 * the wall-clock fallback); QUERY_ELAPSED samples and returns 0
 * only once init_ms is set and now >= init_ms. The direct-call
 * API remains the time source; nothing is fabricated. */
#define CLOCK_CMD_MAGIC 0x434c4b31u /* "CLK1" */
typedef enum {
    CLOCK_CMD_SAMPLE = 1,
    CLOCK_CMD_QUERY_MONOTONIC,
    CLOCK_CMD_QUERY_ELAPSED
} ClockCmdOp;
typedef struct {
    uint32_t magic;
    int32_t op;            /* ClockCmdOp */
    int32_t reserved;      /* must be 0 */
} ClockCmdMsg;

ClockState* clock_module_state(void);
Module* clock_module(void);

#endif
