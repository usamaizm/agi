#ifndef TIMER_H
#define TIMER_H

/*
 * timer.h — deadlines and periodic wakeups.
 *
 * One-shot and periodic timers that deliver MSG_TIMER messages to a
 * port when they fire (evolution research §16.3). Timer does not own
 * a thread: reactor (or any loop) calls timer_fire_due() each
 * iteration, and timer_next_deadline_ms() tells the loop how long it
 * may block.
 *
 * Periodic timers schedule from the previous deadline, not from fire
 * time, so they do not accumulate drift. If the loop falls more than
 * one period behind, missed beats are skipped (counted in
 * TimerState.skipped_beats) rather than replayed in a burst.
 *
 * Payloads are copied at set time and capped at MAX_MESSAGE_SIZE.
 */

#include "module.h"
#include "port.h"
#include "error.h"
#include <stddef.h>
#include <stdint.h>

#define TIMER_MAX 128

typedef struct {
    int active;
    int id;
    int64_t deadline_ms;      /* absolute, on the clock_now_ms() scale */
    int64_t interval_ms;      /* 0 = one-shot */
    int port;
    size_t payload_size;
    char payload[MAX_MESSAGE_SIZE];
} TimerEntry;

typedef struct {
    TimerEntry timers[TIMER_MAX];
    int next_id;
    long fired_count;
    long skipped_beats;
} TimerState;

void timer_init(void* state);
void timer_run(void* state);
void timer_cleanup(void* state);

/* Returns timer id > 0 on success, 0 on failure (reported). */
/* Arm a one-shot timer; returns positive id or 0 on invalid input/table exhaustion. */
int timer_set(int64_t delay_ms, int port, const void* payload, size_t size);
/* Arm a repeating timer with a positive interval; returns id or 0 on failure. */
int timer_set_periodic(int64_t interval_ms, int port, const void* payload, size_t size);
/* Cancel an armed timer; AGI_OK or a reported not-found/error status. */
agi_status timer_cancel(int timer_id);
/* Milliseconds until the next deadline (>= 0), or -1 when no timers
 * are armed (the caller may then block indefinitely). */
long timer_next_deadline_ms(void);
int timer_active_count(void);   /* armed timers right now (diagnostics) */
/* Deliver every currently due timer once; periodic timers skip missed intervals. */
void timer_fire_due(void);

#define TIMER_ARM_PAYLOAD_MAX 128

/* Binary MSG_NOTIFY payload for timer_handle_message. Exactly
 * one of delay_ms (one-shot, interval_ms == 0) or interval_ms
 * (periodic, delay_ms == 0) arms the timer. */
typedef struct {
    int64_t delay_ms;     /* >= 0 */
    int64_t interval_ms;  /* >= 0; > 0 means periodic */
    int port;             /* >= 0, delivery port */
    int payload_size;     /* 0..TIMER_ARM_PAYLOAD_MAX */
    char payload[TIMER_ARM_PAYLOAD_MAX];  /* zero padding past
                                             payload_size */
} TimerArmMsg;

/* Real handler (dummy-handler tranche 12): MSG_NOTIFY
 * TimerArmMsg arms one timer exactly through timer_set /
 * timer_set_periodic and delivers nothing itself. Unknown
 * types and malformed payloads reject (-1) with state
 * untouched. */
int timer_handle_message(const Message* msg);

TimerState* timer_module_state(void);
Module* timer_module(void);

#endif
