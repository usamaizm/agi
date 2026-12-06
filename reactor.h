#ifndef REACTOR_H
#define REACTOR_H

/*
 * reactor.h — the event loop and supervision.
 *
 * Evolution research §16.1: ONE loop. reactor_loop() drives
 * kernel_poll_once() with a timeout derived from the next timer
 * deadline, fires due timers, and repeats. It does not create a
 * second competing loop: kernel_run() remains for the current
 * entry points until main switches to reactor_loop() (the loop flip
 * is docs/NERVOUS_SYSTEM.md §6.4 step 3, tracked by issue #13).
 * Handler registration stays with kernel_register_module();
 * reactor invents no parallel registry. Scheduler keeps policy
 * (priorities/intervals); reactor is mechanism.
 *
 * Supervision: kernel_poll_once() discards handle_message
 * return values today, so reactor cannot observe handler failures
 * until the one-line hook in INTEGRATION.md lands
 * (reactor_note_handler_result). The supervision logic itself is
 * complete: consecutive failures -> logical restart (init re-run via
 * an installed hook; install module_registry_init_by_name) ->
 * escalation (unregister from dispatch + broadcast notice).
 * Escalation uses kernel_unregister_module() because no generic
 * Module*-by-name accessor exists to set Module.active.
 *
 * reactor_run(void*) is the module-contract step (one non-blocking
 * iteration: fire due timers) so the module composes with today's
 * poll loop. reactor_loop(void) is the blocking loop (§16.1's
 * reactor_run(void); renamed to avoid colliding with the
 * module-contract signature).
 *
 * Save-on-exit (issue #19) hooks into reactor_cleanup() once a
 * module cleanup chain exists; today there is none to call.
 */

#include "module.h"
#include "error.h"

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

void reactor_loop(void);
void reactor_loop_n(long max_iterations);   /* bounded loop for tests; <0 = until stop */
void reactor_request_stop(void);
/* Arm a periodic MSG_TIMER to the reactor's own port so the loop
 * wakes at least every interval_ms for housekeeping even when no
 * traffic arrives. Returns the timer id, or 0 if the reactor port
 * does not exist yet. */
int reactor_arm_heartbeat(long interval_ms);
void reactor_note_handler_result(const char* module_name, int result);
void reactor_set_failure_threshold(const char* module_name, int threshold);
void reactor_set_restart_hook(int (*restart_fn)(const char* module_name));
const SupervisedModule* reactor_supervision_for(const char* module_name);

ReactorState* reactor_module_state(void);
Module* reactor_module(void);

#endif
