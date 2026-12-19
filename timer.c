#include "timer.h"
#include "clock.h"
#include <limits.h>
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

static int64_t add_saturating(int64_t left, int64_t right) {
    if (right > 0 && left > INT64_MAX - right) return INT64_MAX;
    if (right < 0 && left < INT64_MIN - right) return INT64_MIN;
    return left + right;
}

static int timer_alloc(int64_t delay_or_interval_ms, int periodic, int port,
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
        /* Allocate an id no armed timer holds. The counter may
         * wrap, but reuse of a live id would make cancel and
         * delivery ambiguous, so scan instead of restarting. */
        int id = state.next_id;
        for (int probe = 0; probe < TIMER_MAX + 1; probe++) {
            id = (id >= INT_MAX) ? 1 : id + 1;
            int taken = 0;
            for (int j = 0; j < TIMER_MAX; j++) {
                if (state.timers[j].active && state.timers[j].id == id) {
                    taken = 1;
                    break;
                }
            }
            if (!taken) break;
            if (probe == TIMER_MAX) {
                AGI_REPORT(AGI_ERR_FULL, "timer_set: no free timer id");
                return 0;
            }
        }
        state.next_id = id;
        memset(t, 0, sizeof(*t));
        t->active = 1;
        t->id = id;
        t->deadline_ms = add_saturating(clock_now_ms(), delay_or_interval_ms);
        t->interval_ms = periodic ? delay_or_interval_ms : 0;
        t->port = port;
        t->payload_size = size;
        if (size > 0) memcpy(t->payload, payload, size);
        return t->id;
    }
    AGI_REPORT(AGI_ERR_FULL, "timer_set: timer table full");
    return 0;
}

int timer_set(int64_t delay_ms, int port, const void* payload, size_t size) {
    return timer_alloc(delay_ms, 0, port, payload, size);
}

int timer_set_periodic(int64_t interval_ms, int port, const void* payload, size_t size) {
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
    int64_t now = clock_now_ms();
    int64_t best = -1;
    for (int i = 0; i < TIMER_MAX; i++) {
        if (!state.timers[i].active) continue;
        int64_t remaining = state.timers[i].deadline_ms - now;
        if (remaining < 0) remaining = 0;
        if (best < 0 || remaining < best) best = remaining;
    }
    return best > LONG_MAX ? LONG_MAX : (long)best;
}

void timer_fire_due(void) {
    int64_t now = clock_now_ms();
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
            int64_t next_deadline = add_saturating(t->deadline_ms,
                                                   t->interval_ms);
            while (next_deadline <= now && next_deadline != INT64_MAX) {
                next_deadline = add_saturating(next_deadline, t->interval_ms);
                state.skipped_beats++;
            }
            if (next_deadline == INT64_MAX) {
                t->active = 0;
            } else {
                t->deadline_ms = next_deadline;
            }
        } else {
            t->active = 0;
        }
    }
}

int timer_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(TimerArmMsg)) {
        return -1;
    }
    TimerArmMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    if (payload.delay_ms < 0 || payload.interval_ms < 0 ||
        (payload.delay_ms > 0 && payload.interval_ms > 0) ||
        payload.port < 0 ||
        payload.payload_size < 0 ||
        payload.payload_size > TIMER_ARM_PAYLOAD_MAX) {
        return -1;
    }
    for (int i = payload.payload_size; i < TIMER_ARM_PAYLOAD_MAX; i++) {
        if (payload.payload[i] != '\0') return -1;
    }
    int id = payload.interval_ms > 0
        ? timer_set_periodic(payload.interval_ms, payload.port,
                             payload.payload,
                             (size_t)payload.payload_size)
        : timer_set(payload.delay_ms, payload.port, payload.payload,
                    (size_t)payload.payload_size);
    return id > 0 ? 0 : -1;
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
