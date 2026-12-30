/*
 * reactor.c — supervision and the blocking event loop.
 *
 * reactor_loop() blocks on the port fabric until work or a timer
 * deadline exists (a queued bus frame is work: kernel_poll_once
 * arbitrates it into receiver mailboxes each causal round, and
 * publishing wakes the wait); reactor_run() fires due timers when
 * explicitly
 * activated. A restart hook lets the reactor restart a module
 * after consecutive handler failures. See docs/NERVOUS_SYSTEM.md.
 */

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
    reactor_init(state_ptr);
    /* The registry-wide cleanup chain exists since 2026-12-06
     * (module_registry_cleanup_all, generated chains); main runs
     * it at shutdown after save-on-exit. The reactor itself holds
     * no persistent state to flush. */
}

void reactor_loop_n(long max_iterations) {
    long done = 0;
    while (!state.stop_requested && !kernel_shutdown_requested() &&
           (max_iterations < 0 || done < max_iterations)) {
        long timeout_ms = timer_next_deadline_ms();   /* block until a message or actual deadline */
        kernel_poll_once(timeout_ms);
        /* Do not enqueue a fresh timer event after signal-driven shutdown.
         * kernel_poll_once completes the current drain before returning. */
        if (state.stop_requested || kernel_shutdown_requested()) break;
        timer_fire_due();
        state.iterations++;
        done++;
    }
}

void reactor_loop(void) {
    reactor_loop_n(-1);
}

void reactor_request_stop(void) {
    state.stop_requested = 1;
    kernel_shutdown();   /* wakes the global wait handle poll_once blocks on */
}

static SupervisedModule* supervision_entry(const char* module_name, int create) {
    if (!module_name || !module_name[0] ||
        strlen(module_name) >= REACTOR_NAME_MAX) return NULL;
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
            int restart_result = restart_hook(e->name);
            if (restart_result != 0) {
                if (kernel_unregister_module(e->name) != 0) {
                    LOG(LOG_ERROR, "reactor could not unregister '%s' after restart failure",
                        e->name);
                }
                e->disabled = 1;
                state.escalations_total++;
                LOG(LOG_ERROR, "reactor disabled module '%s': supervised restart failed",
                    e->name);
                return;
            }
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
    if (threshold < 0) return;
    SupervisedModule* e = supervision_entry(module_name, 1);
    if (e) e->failure_threshold = threshold;
}

void reactor_set_restart_hook(int (*restart_fn)(const char* module_name)) {
    restart_hook = restart_fn;
}

const SupervisedModule* reactor_supervision_for(const char* module_name) {
    return supervision_entry(module_name, 0);
}

int reactor_handle_message(const Message* msg) {
    if (msg && msg->type == MSG_REQUEST && msg->size == sizeof(ReactorCmdMsg)) {
        ReactorCmdMsg p; memcpy(&p, msg->data, sizeof(p));
        if (p.magic != REACTOR_CMD_MAGIC) return -1;
    if (!memchr(p.name,0,sizeof p.name)||!p.name[0]) return -1;
    if (p.op==REACTOR_CMD_NOTE_RESULT) { reactor_note_handler_result(p.name,p.result); return reactor_supervision_for(p.name)?0:-1; }
    if (p.op==REACTOR_CMD_SET_THRESHOLD) { if(p.threshold<0) return -1; reactor_set_failure_threshold(p.name,p.threshold); const SupervisedModule* e=reactor_supervision_for(p.name); return e&&e->failure_threshold==p.threshold?0:-1; }
    return -1;
    }
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(ReactorReportMsg)) {
        return -1;
    }
    ReactorReportMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    if (state.supervised_count < 0 ||
        state.supervised_count > REACTOR_MAX_SUPERVISED ||
        state.default_failure_threshold < 0 ||
        state.max_restarts < 0 || state.iterations < 0 ||
        state.restarts_total < 0 || state.escalations_total < 0 ||
        (payload.stop_requested != 0 &&
         payload.stop_requested != 1)) {
        return -1;
    }
    int64_t disabled = 0;
    int64_t calls = 0;
    int64_t failures = 0;
    int64_t named = 0;
    for (int i = 0; i < REACTOR_MAX_SUPERVISED; i++) {
        const SupervisedModule* e = &state.supervised[i];
        if (!e->name[0]) continue;
        named++;
        if (e->disabled) disabled++;
        calls += (int64_t)e->handler_calls;
        failures += (int64_t)e->handler_failures;
    }
    if (payload.supervised_count != (int64_t)state.supervised_count ||
        payload.supervised_count != named ||
        payload.disabled_count != disabled ||
        payload.default_failure_threshold !=
            (int64_t)state.default_failure_threshold ||
        payload.max_restarts != (int64_t)state.max_restarts ||
        payload.iterations != (int64_t)state.iterations ||
        payload.restarts_total != (int64_t)state.restarts_total ||
        payload.escalations_total !=
            (int64_t)state.escalations_total ||
        payload.handler_calls != calls ||
        payload.handler_failures != failures ||
        payload.stop_requested !=
            (state.stop_requested ? 1 : 0)) {
        return -1;
    }
    return 0;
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
