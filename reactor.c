#include "reactor.h"
#include "kernel.h"
#include "timer.h"
#include "logging.h"
#include <stdio.h>
#include <string.h>

static ReactorState state = {0};
static int (*restart_hook)(const char* module_name) = NULL;

void reactor_init(void* state_ptr) {
    ReactorState* s = (ReactorState*)state_ptr;
    if (!s) return;
    memset(s, 0, sizeof(ReactorState));
    s->default_failure_threshold = 3;
    s->max_restarts = 3;
}

void reactor_run(void* state_ptr) {
    (void)state_ptr;
    timer_fire_due();
}

void reactor_cleanup(void* state_ptr) {
    (void)state_ptr;
    /* The registry-wide cleanup chain exists since 2026-12-06
     * (module_registry_cleanup_all, generated chains); main runs
     * it at shutdown after save-on-exit. The reactor itself holds
     * no persistent state to flush. */
}

void reactor_loop_n(long max_iterations) {
    long done = 0;
    while (!state.stop_requested && !kernel_shutdown_requested() &&
           (max_iterations < 0 || done < max_iterations)) {
        long timeout_ms = timer_next_deadline_ms();   /* -1 = block until a message */
        kernel_poll_once(timeout_ms);
        timer_fire_due();
        state.iterations++;
        done++;
    }
}

int reactor_arm_heartbeat(long interval_ms) {
    int port = kernel_get_port("reactor");
    if (port < 0) return 0;
    /* The MSG_TIMER lands on the reactor's own port and is absorbed
     * by its handler; the wake is the point — it bounds how long
     * housekeeping (the run_autonomous sweep) can starve while the
     * loop otherwise blocks until the next message. */
    return timer_set_periodic(interval_ms, port, "heartbeat", sizeof("heartbeat"));
}

void reactor_loop(void) {
    reactor_loop_n(-1);
}

void reactor_request_stop(void) {
    state.stop_requested = 1;
    kernel_shutdown();   /* wakes the global wait handle poll_once blocks on */
}

static SupervisedModule* supervision_entry(const char* module_name, int create) {
    if (!module_name) return NULL;
    for (int i = 0; i < REACTOR_MAX_SUPERVISED; i++) {
        if (state.supervised[i].name[0] &&
            strcmp(state.supervised[i].name, module_name) == 0) {
            return &state.supervised[i];
        }
    }
    if (!create) return NULL;
    for (int i = 0; i < REACTOR_MAX_SUPERVISED; i++) {
        if (state.supervised[i].name[0] == '\0') {
            SupervisedModule* e = &state.supervised[i];
            memset(e, 0, sizeof(*e));
            strncpy(e->name, module_name, sizeof(e->name) - 1);
            e->name[sizeof(e->name) - 1] = '\0';
            state.supervised_count++;
            return e;
        }
    }
    return NULL;
}

void reactor_note_handler_result(const char* module_name, int result) {
    SupervisedModule* e = supervision_entry(module_name, 1);
    if (!e) return;
    e->handler_calls++;
    if (result == 0) {
        e->consecutive_failures = 0;
        return;
    }
    e->handler_failures++;
    e->consecutive_failures++;
    if (e->disabled) return;
    int threshold = e->failure_threshold > 0 ? e->failure_threshold
                                             : state.default_failure_threshold;
    if (e->consecutive_failures < threshold) return;
    e->consecutive_failures = 0;
    if (e->restarts < state.max_restarts) {
        if (restart_hook) {
            restart_hook(e->name);   /* logical restart: re-run module init */
            LOG(LOG_WARN, "reactor restarted module '%s' after %d consecutive handler failures",
                e->name, threshold);
        } else {
            LOG(LOG_WARN, "reactor: module '%s' hit failure threshold; no restart hook installed",
                e->name);
        }
        e->restarts++;
        state.restarts_total++;
    } else {
        /* Escalation: remove from dispatch and tell everyone. */
        kernel_unregister_module(e->name);
        char notice[64];
        snprintf(notice, sizeof(notice), "reactor: module disabled: %s", e->name);
        kernel_broadcast(-1, notice, strlen(notice) + 1);
        LOG(LOG_ERROR, "reactor disabled module '%s' after %d restarts", e->name, e->restarts);
        e->disabled = 1;
        state.escalations_total++;
    }
}

void reactor_set_failure_threshold(const char* module_name, int threshold) {
    SupervisedModule* e = supervision_entry(module_name, 1);
    if (e) e->failure_threshold = threshold;
}

void reactor_set_restart_hook(int (*restart_fn)(const char* module_name)) {
    restart_hook = restart_fn;
}

const SupervisedModule* reactor_supervision_for(const char* module_name) {
    return supervision_entry(module_name, 0);
}

ReactorState* reactor_module_state(void) {
    return &state;
}

Module* reactor_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "reactor", &state, reactor_init, reactor_run, reactor_cleanup);
    }
    return &m;
}
