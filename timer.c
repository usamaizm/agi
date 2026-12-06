#include "timer.h"
#include "clock.h"
#include <string.h>

static TimerState state = {0};

void timer_init(void* state_ptr) {
    TimerState* s = (TimerState*)state_ptr;
    if (!s) return;
    memset(s, 0, sizeof(TimerState));
}

void timer_run(void* state_ptr) {
    (void)state_ptr;
    timer_fire_due();
}

void timer_cleanup(void* state_ptr) {
    (void)state_ptr;
}

static int timer_alloc(long delay_or_interval_ms, int periodic, int port,
                       const void* payload, size_t size) {
    if (port < 0 || size > MAX_MESSAGE_SIZE || (size > 0 && !payload)) {
        AGI_REPORT(AGI_ERR_INVALID, "timer_set: bad port or payload");
        return 0;
    }
    if (periodic && delay_or_interval_ms <= 0) {
        AGI_REPORT(AGI_ERR_INVALID, "timer_set_periodic: interval must be > 0");
        return 0;
    }
    if (!periodic && delay_or_interval_ms < 0) {
        AGI_REPORT(AGI_ERR_INVALID, "timer_set: delay must be >= 0");
        return 0;
    }
    for (int i = 0; i < TIMER_MAX; i++) {
        TimerEntry* t = &state.timers[i];
        if (t->active) continue;
        memset(t, 0, sizeof(*t));
        t->active = 1;
        t->id = ++state.next_id;
        if (t->id <= 0) {           /* id counter wrapped; restart it */
            state.next_id = 1;
            t->id = 1;
        }
        t->deadline_ms = clock_now_ms() + delay_or_interval_ms;
        t->interval_ms = periodic ? delay_or_interval_ms : 0;
        t->port = port;
        t->payload_size = size;
        if (size > 0) memcpy(t->payload, payload, size);
        return t->id;
    }
    AGI_REPORT(AGI_ERR_FULL, "timer_set: timer table full");
    return 0;
}

int timer_set(long delay_ms, int port, const void* payload, size_t size) {
    return timer_alloc(delay_ms, 0, port, payload, size);
}

int timer_set_periodic(long interval_ms, int port, const void* payload, size_t size) {
    return timer_alloc(interval_ms, 1, port, payload, size);
}

agi_status timer_cancel(int timer_id) {
    for (int i = 0; i < TIMER_MAX; i++) {
        if (state.timers[i].active && state.timers[i].id == timer_id) {
            state.timers[i].active = 0;
            return AGI_OK;
        }
    }
    return AGI_REPORT(AGI_ERR_NOT_FOUND, "timer_cancel: unknown timer id");
}

int timer_active_count(void) {
    int count = 0;
    for (int i = 0; i < TIMER_MAX; i++) {
        if (state.timers[i].active) count++;
    }
    return count;
}

long timer_next_deadline_ms(void) {
    long now = clock_now_ms();
    long best = -1;
    for (int i = 0; i < TIMER_MAX; i++) {
        if (!state.timers[i].active) continue;
        long remaining = state.timers[i].deadline_ms - now;
        if (remaining < 0) remaining = 0;
        if (best < 0 || remaining < best) best = remaining;
    }
    return best;
}

void timer_fire_due(void) {
    long now = clock_now_ms();
    PortManager* pm = get_port_manager();
    int from_port = port_find(pm, "timer");   /* -1 (system) when unregistered */
    for (int i = 0; i < TIMER_MAX; i++) {
        TimerEntry* t = &state.timers[i];
        if (!t->active || t->deadline_ms > now) continue;
        if (port_send(pm, from_port, t->port, t->payload, t->payload_size, MSG_TIMER) == 0) {
            state.fired_count++;
        } else {
            AGI_REPORT(AGI_ERR_IO, "timer_fire_due: MSG_TIMER delivery failed");
        }
        if (t->interval_ms > 0) {
            /* Schedule from the previous deadline; skip missed beats. */
            t->deadline_ms += t->interval_ms;
            while (t->deadline_ms <= now) {
                t->deadline_ms += t->interval_ms;
                state.skipped_beats++;
            }
        } else {
            t->active = 0;
        }
    }
}

TimerState* timer_module_state(void) {
    return &state;
}

Module* timer_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "timer", &state, timer_init, timer_run, timer_cleanup);
    }
    return &m;
}
