#ifndef REACTOR_H
#define REACTOR_H

/*
 * reactor.h — event reactor and module supervision.
 *
 * The reactor is the single owner of event-loop progression. It blocks
 * on mailbox activity or the next explicit timer deadline; no periodic
 * heartbeat or module sweep is used. kernel_run() is a blocking wrapper
 * over the same event-driven kernel.
 *
 * Message handlers report their result to supervision. Repeated failures
 * may trigger a registered restart hook and, after the configured limit,
 * module unregistration. Registry mutation and unregister remain reactor-
 * quiescent operations; worker concurrency is not yet enabled.
 *
 * reactor_run(void*) is a module callback that fires due timers when
 * explicitly activated. reactor_loop() is the blocking event loop.
 * Each iteration's kernel_poll_once() also arbitrates queued node-bus
 * frames into receiver mailboxes (kernel bus dispatch hook), so bus
 * traffic — typed TX announcements included — flows through the
 * reactor/kernel loop itself, not only through the harness pump;
 * publishing a frame wakes a blocked reactor.
 */

#include "module.h"
#include "error.h"
#include "port.h"
#include <stdint.h>

#define REACTOR_MAX_SUPERVISED 64
#define REACTOR_NAME_MAX 32

typedef struct {
    char name[REACTOR_NAME_MAX];
    int consecutive_failures;
    int failure_threshold;   /* 0 = use module default */
    int restarts;
    int disabled;
    long handler_calls;
    long handler_failures;
} SupervisedModule;

typedef struct {
    SupervisedModule supervised[REACTOR_MAX_SUPERVISED];
    int supervised_count;
    int default_failure_threshold;  /* default 3 */
    int max_restarts;               /* default 3, then escalate */
    long iterations;
    long restarts_total;
    long escalations_total;
    int stop_requested;
} ReactorState;

void reactor_init(void* state);
void reactor_run(void* state);
void reactor_cleanup(void* state);

/* Run the event loop until stop/shutdown is requested. */
void reactor_loop(void);
/* Test helper: run at most max_iterations; negative means until stopped. */
void reactor_loop_n(long max_iterations);   /* bounded loop for tests; <0 = until stop */
void reactor_request_stop(void);
/* Feed a handler result into restart/escalation supervision (0 = success). */
void reactor_note_handler_result(const char* module_name, int result);
void reactor_set_failure_threshold(const char* module_name, int threshold);
/* Install the optional logical-restart callback; NULL disables restart attempts. */
void reactor_set_restart_hook(int (*restart_fn)(const char* module_name));
const SupervisedModule* reactor_supervision_for(const char* module_name);

/* Binary MSG_NOTIFY payload: a totals-only assertion
 * against the live supervision table. Every field must
 * match current state exactly (stop_requested exactly
 * 0/1); a report claiming different supervision totals
 * rejects untouched. No handler result, threshold, or
 * stop is ever accepted by message: noting results,
 * setting thresholds, and requesting stop stay the
 * explicit reactor_* paths. */
typedef struct {
    int64_t supervised_count;
    int64_t disabled_count;
    int64_t default_failure_threshold;
    int64_t max_restarts;
    int64_t iterations;
    int64_t restarts_total;
    int64_t escalations_total;
    int64_t handler_calls;
    int64_t handler_failures;
    int32_t stop_requested;
} ReactorReportMsg;

/* Real handler (dummy-handler tranche 43): MSG_NOTIFY
 * ReactorReportMsg validates the producer-reported
 * totals. Unknown types and malformed payloads reject
 * (-1) with state untouched. */
#define REACTOR_CMD_MAGIC 0x52435431u
typedef enum { REACTOR_CMD_NOTE_RESULT=1, REACTOR_CMD_SET_THRESHOLD=2 } ReactorCmdOp;
typedef struct { uint32_t magic; int32_t op; char name[REACTOR_NAME_MAX]; int32_t result; int32_t threshold; } ReactorCmdMsg;
/* MSG_REQUEST command payload (handler tranche 1): typed, magic-checked,
 * fail-closed; invokes the real API, state untouched on reject.
 * MSG_NOTIFY report-sync above is retained as consistency check. */
int reactor_handle_message(const Message* msg);

ReactorState* reactor_module_state(void);
Module* reactor_module(void);

#endif
