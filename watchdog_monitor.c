#include "watchdog_monitor.h"

#include <limits.h>
#include <string.h>

static int name_valid(const char* name) {
    if (!name || name[0] == '\0') return 0;
    return strlen(name) < WATCHDOG_MONITOR_NAME_MAX;
}

static WatchdogMonitorWatch* find_mutable(WatchdogMonitorState* state,
                                          const char* name) {
    if (!state || !name_valid(name)) return NULL;
    for (int i = 0; i < WATCHDOG_MONITOR_MAX_WATCHES; i++) {
        WatchdogMonitorWatch* w = &state->watches[i];
        if (w->active && strcmp(w->name, name) == 0) return w;
    }
    return NULL;
}

static void recount(WatchdogMonitorState* state) {
    state->count = 0;
    state->alive_count = 0;
    state->expired_count = 0;
    state->unknown_count = 0;
    for (int i = 0; i < WATCHDOG_MONITOR_MAX_WATCHES; i++) {
        const WatchdogMonitorWatch* w = &state->watches[i];
        if (!w->active) continue;
        state->count++;
        switch (w->status) {
            case WATCHDOG_MONITOR_ALIVE:
                state->alive_count++;
                break;
            case WATCHDOG_MONITOR_EXPIRED:
                state->expired_count++;
                break;
            case WATCHDOG_MONITOR_UNKNOWN:
            default:
                state->unknown_count++;
                break;
        }
    }
}

void watchdog_monitor_init(void* state_ptr) {
    WatchdogMonitorState* state = (WatchdogMonitorState*)state_ptr;
    if (!state) return;
    memset(state, 0, sizeof(*state));
    state->last_check_ms = -1;
}

void watchdog_monitor_run(void* state_ptr) {
    /* Ticking invents no heartbeats and expires nothing without a
     * caller-supplied time; summaries recount exactly. */
    WatchdogMonitorState* state = (WatchdogMonitorState*)state_ptr;
    if (!state) return;
    recount(state);
}

void watchdog_monitor_cleanup(void* state_ptr) {
    watchdog_monitor_init(state_ptr);
}

int watchdog_monitor_register(WatchdogMonitorState* state, const char* name,
                              int64_t interval_ms, int64_t now_ms) {
    if (!state || !name_valid(name) || interval_ms <= 0 || now_ms < 0 ||
        now_ms > INT64_MAX - interval_ms) {
        return -1;
    }
    WatchdogMonitorWatch* w = find_mutable(state, name);
    if (!w) {
        for (int i = 0; i < WATCHDOG_MONITOR_MAX_WATCHES; i++) {
            if (!state->watches[i].active) {
                w = &state->watches[i];
                break;
            }
        }
        if (!w) return -1;
    }
    memset(w, 0, sizeof(*w));
    memcpy(w->name, name, strlen(name) + 1);
    w->active = 1;
    w->interval_ms = interval_ms;
    w->registered_ms = now_ms;
    w->last_beat_ms = -1;
    w->status = WATCHDOG_MONITOR_UNKNOWN;
    recount(state);
    return 0;
}

int watchdog_monitor_beat(WatchdogMonitorState* state, const char* name,
                          int64_t now_ms) {
    WatchdogMonitorWatch* w = find_mutable(state, name);
    if (!w || now_ms < w->registered_ms ||
        (w->beats > 0 && now_ms < w->last_beat_ms) ||
        now_ms > INT64_MAX - w->interval_ms) {
        return -1;
    }
    w->last_beat_ms = now_ms;
    w->beats++;
    w->status = WATCHDOG_MONITOR_ALIVE;
    state->total_beats++;
    recount(state);
    return 0;
}

int watchdog_monitor_check(WatchdogMonitorState* state, int64_t now_ms) {
    if (!state || now_ms < 0 || now_ms < state->last_check_ms) return -1;
    state->last_check_ms = now_ms;
    for (int i = 0; i < WATCHDOG_MONITOR_MAX_WATCHES; i++) {
        WatchdogMonitorWatch* w = &state->watches[i];
        if (!w->active || w->status == WATCHDOG_MONITOR_EXPIRED) continue;
        int64_t base = w->beats > 0 ? w->last_beat_ms : w->registered_ms;
        if (now_ms > base + w->interval_ms) {
            w->status = WATCHDOG_MONITOR_EXPIRED;
            w->expiry_episodes++;
            state->total_expiry_episodes++;
        }
    }
    recount(state);
    return state->expired_count;
}

const WatchdogMonitorWatch* watchdog_monitor_find(
    const WatchdogMonitorState* state, const char* name) {
    if (!state || !name_valid(name)) return NULL;
    for (int i = 0; i < WATCHDOG_MONITOR_MAX_WATCHES; i++) {
        const WatchdogMonitorWatch* w = &state->watches[i];
        if (w->active && strcmp(w->name, name) == 0) return w;
    }
    return NULL;
}

int64_t watchdog_monitor_time_to_deadline_ms(
    const WatchdogMonitorState* state, const char* name, int64_t now_ms) {
    const WatchdogMonitorWatch* w = watchdog_monitor_find(state, name);
    if (!w) return INT64_MIN;
    int64_t base = w->beats > 0 ? w->last_beat_ms : w->registered_ms;
    return base + w->interval_ms - now_ms;
}

static WatchdogMonitorState module_state = {0};

int watchdog_monitor_handle_message(const Message* msg) {
    if (!msg || msg->is_remote || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(WatchdogMonitorCommandMsg)) {
        return -1;
    }
    WatchdogMonitorCommandMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    if (payload.magic != WATCHDOG_MONITOR_MAGIC) return -1;
    if (payload.op == WATCHDOG_MONITOR_OP_CHECK) {
        return watchdog_monitor_check(&module_state, payload.now_ms) < 0
                   ? -1
                   : 0;
    }
    size_t i = 0;
    while (i < sizeof(payload.name) && payload.name[i] != '\0') i++;
    if (i == 0 || i >= sizeof(payload.name)) return -1;
    for (size_t j = i + 1; j < sizeof(payload.name); j++) {
        if (payload.name[j] != '\0') return -1;
    }
    if (payload.op == WATCHDOG_MONITOR_OP_REGISTER) {
        return watchdog_monitor_register(&module_state, payload.name,
                                         payload.interval_ms,
                                         payload.now_ms);
    }
    if (payload.op == WATCHDOG_MONITOR_OP_BEAT) {
        return watchdog_monitor_beat(&module_state, payload.name,
                                     payload.now_ms);
    }
    return -1;
}

WatchdogMonitorState* watchdog_monitor_module_state(void) {
    return &module_state;
}

Module* watchdog_monitor_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "watchdog_monitor", &module_state,
                      watchdog_monitor_init, watchdog_monitor_run,
                      watchdog_monitor_cleanup);
    }
    return &m;
}
