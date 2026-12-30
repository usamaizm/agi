#include "accumulators.h"
#include "clock.h"
#include "port.h"
#include <math.h>
#include <string.h>

static AccumulatorsState state = {0};

void accumulators_init(void* state_ptr) {
    AccumulatorsState* s = (AccumulatorsState*)state_ptr;
    if (!s) return;
    memset(s, 0, sizeof(AccumulatorsState));
}

void accumulators_cleanup(void* state_ptr) {
    accumulators_init(state_ptr);
}

Accumulator* accumulator_find(const char* name) {
    if (!name) return NULL;
    for (int i = 0; i < ACCUMULATOR_MAX; i++) {
        if (state.items[i].active && strcmp(state.items[i].name, name) == 0) {
            return &state.items[i];
        }
    }
    return NULL;
}

static void apply_leak(Accumulator* a, int64_t now_ms) {
    int64_t dt = now_ms - a->last_update_ms;
    if (dt <= 0) return;
    if (a->leak_per_ms > 0.0f) {
        float k = 1.0f - expf(-a->leak_per_ms * (float)dt);
        a->value += (a->setpoint - a->value) * k;
    }
    a->last_update_ms = now_ms;
}

static float clamp_value(const Accumulator* a, float value) {
    if (value < a->min) return a->min;
    if (value > a->max) return a->max;
    return value;
}

agi_status accumulator_create(const char* name, float setpoint, float leak_per_ms, float min, float max) {
    if (!name || name[0] == '\0' || strlen(name) >= ACCUMULATOR_NAME_MAX ||
        !isfinite(setpoint) || !isfinite(leak_per_ms) ||
        !isfinite(min) || !isfinite(max) || min > max ||
        leak_per_ms < 0.0f || setpoint < min || setpoint > max) {
        return AGI_REPORT(AGI_ERR_INVALID, "accumulator_create: bad name or range");
    }
    if (accumulator_find(name)) {
        return AGI_REPORT(AGI_ERR_STATE, "accumulator_create: name already exists");
    }
    for (int i = 0; i < ACCUMULATOR_MAX; i++) {
        Accumulator* a = &state.items[i];
        if (a->active) continue;
        memset(a, 0, sizeof(*a));
        strncpy(a->name, name, sizeof(a->name) - 1);
        a->name[sizeof(a->name) - 1] = '\0';
        a->active = 1;
        a->setpoint = setpoint;
        a->value = setpoint;
        a->leak_per_ms = leak_per_ms;
        a->min = min;
        a->max = max;
        a->threshold_port = -1;
        a->last_update_ms = clock_now_ms();
        a->last_fed_ms = a->last_update_ms;
        a->prev_pid_ms = a->last_update_ms;
        state.count++;
        return AGI_OK;
    }
    return AGI_REPORT(AGI_ERR_FULL, "accumulator_create: table full");
}

agi_status accumulator_set_max_add(const char* name, float max_add) {
    Accumulator* a = accumulator_find(name);
    if (!a) return AGI_REPORT(AGI_ERR_NOT_FOUND, "accumulator_set_max_add: unknown accumulator");
    if (!isfinite(max_add)) {
        return AGI_REPORT(AGI_ERR_INVALID, "accumulator_set_max_add: non-finite max_add");
    }
    a->max_add = max_add < 0.0f ? 0.0f : max_add;
    return AGI_OK;
}

void accumulator_add(const char* name, float delta) {
    Accumulator* a = accumulator_find(name);
    if (!a) {
        AGI_REPORT(AGI_ERR_NOT_FOUND, "accumulator_add: unknown accumulator");
        return;
    }
    if (!isfinite(delta)) {
        AGI_REPORT(AGI_ERR_INVALID, "accumulator_add: non-finite delta");
        return;
    }
    int64_t now = clock_now_ms();
    apply_leak(a, now);
    if (a->max_add > 0.0f) {
        if (delta > a->max_add) delta = a->max_add;
        if (delta < -a->max_add) delta = -a->max_add;
    }
    a->value = clamp_value(a, a->value + delta);
    a->last_fed_ms = now;
    a->watchdog_fired = 0;   /* feeding re-arms the watchdog */
}

float accumulator_get(const char* name) {
    Accumulator* a = accumulator_find(name);
    if (!a) {
        AGI_REPORT(AGI_ERR_NOT_FOUND, "accumulator_get: unknown accumulator");
        return 0.0f;
    }
    apply_leak(a, clock_now_ms());
    return a->value;
}

float accumulator_error(const char* name) {
    Accumulator* a = accumulator_find(name);
    if (!a) {
        AGI_REPORT(AGI_ERR_NOT_FOUND, "accumulator_error: unknown accumulator");
        return 0.0f;
    }
    apply_leak(a, clock_now_ms());
    return a->setpoint - a->value;
}

float accumulator_pid(const char* name, float kp, float ki, float kd, int64_t now_ms) {
    Accumulator* a = accumulator_find(name);
    if (!a) {
        AGI_REPORT(AGI_ERR_NOT_FOUND, "accumulator_pid: unknown accumulator");
        return 0.0f;
    }
    if (!isfinite(kp) || !isfinite(ki) || !isfinite(kd)) {
        AGI_REPORT(AGI_ERR_INVALID, "accumulator_pid: non-finite gain");
        return 0.0f;
    }
    apply_leak(a, now_ms);
    float error = a->setpoint - a->value;
    int64_t dt_ms = now_ms - a->prev_pid_ms;
    if (dt_ms <= 0) return kp * error;
    float dt_s = (float)dt_ms / 1000.0f;
    a->integral += error * dt_s;
    /* Anti-windup: keep the integral term within the accumulator's
     * own range so a saturated actuator cannot wind up unboundedly. */
    if (ki > 0.0f) {
        float limit = (a->max - a->min) / ki;
        if (a->integral > limit) a->integral = limit;
        if (a->integral < -limit) a->integral = -limit;
    }
    float derivative = (error - a->prev_error) / dt_s;
    a->prev_error = error;
    a->prev_pid_ms = now_ms;
    return kp * error + ki * a->integral + kd * derivative;
}

agi_status accumulator_watchdog(const char* name, int64_t timeout_ms, int port) {
    Accumulator* a = accumulator_find(name);
    if (!a) return AGI_REPORT(AGI_ERR_NOT_FOUND, "accumulator_watchdog: unknown accumulator");
    if (timeout_ms < 0 || port < 0) {
        return AGI_REPORT(AGI_ERR_INVALID, "accumulator_watchdog: bad timeout or port");
    }
    a->watchdog_timeout_ms = timeout_ms;
    a->watchdog_port = port;
    a->watchdog_fired = 0;
    a->last_fed_ms = clock_now_ms();   /* grace period starts at arming */
    return AGI_OK;
}

agi_status accumulator_on_threshold(const char* name, float threshold, int port) {
    Accumulator* a = accumulator_find(name);
    if (!a) return AGI_REPORT(AGI_ERR_NOT_FOUND, "accumulator_on_threshold: unknown accumulator");
    if (port < 0 || !isfinite(threshold)) {
        return AGI_REPORT(AGI_ERR_INVALID, "accumulator_on_threshold: bad threshold or port");
    }
    a->threshold = threshold;
    a->threshold_port = port;
    a->threshold_armed = 1;
    return AGI_OK;
}

void accumulators_run(void* state_ptr) {
    (void)state_ptr;
    int64_t now = clock_now_ms();
    PortManager* pm = get_port_manager();
    int from_port = port_find(pm, "accumulators");   /* -1 (system) when unregistered */
    for (int i = 0; i < ACCUMULATOR_MAX; i++) {
        Accumulator* a = &state.items[i];
        if (!a->active) continue;
        apply_leak(a, now);
        if (a->watchdog_timeout_ms > 0 && !a->watchdog_fired &&
            now - a->last_fed_ms > a->watchdog_timeout_ms) {
            if (port_send(pm, from_port, a->watchdog_port, a->name,
                          strlen(a->name) + 1, MSG_ERROR) == 0) {
                state.watchdog_alerts++;
            }
            a->watchdog_fired = 1;   /* latched until fed again */
        }
        if (a->threshold_port >= 0) {
            if (a->threshold_armed && a->value >= a->threshold) {
                if (port_send(pm, from_port, a->threshold_port, a->name,
                              strlen(a->name) + 1, MSG_NOTIFY) == 0) {
                    state.threshold_alerts++;
                }
                a->threshold_armed = 0;   /* notify once per crossing */
            } else if (!a->threshold_armed && a->value < a->threshold) {
                a->threshold_armed = 1;   /* re-arm below threshold */
            }
        }
    }
}

int accumulators_handle_message(const Message* msg) {
    if (msg && msg->type == MSG_REQUEST && msg->size == sizeof(AccumulatorsCmdMsg)) {
        AccumulatorsCmdMsg p; memcpy(&p, msg->data, sizeof(p));
        if (p.magic != ACCUMULATORS_CMD_MAGIC) return -1;
    if (!memchr(p.name,0,sizeof p.name)||!p.name[0]) return -1;
    if (p.op==ACCUMULATORS_CMD_CREATE) return accumulator_create(p.name,p.setpoint,p.leak_per_ms,p.min,p.max)==AGI_OK?0:-1;
    if (p.op==ACCUMULATORS_CMD_ADD) { if(!accumulator_find(p.name)||!isfinite(p.delta)) return -1; accumulator_add(p.name,p.delta); return 0; }
    return -1;
    }
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(AccumulatorsReportMsg)) {
        return -1;
    }
    AccumulatorsReportMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    if (state.count < 0 || state.count > ACCUMULATOR_MAX ||
        state.watchdog_alerts < 0 || state.threshold_alerts < 0) {
        return -1;
    }
    int64_t active = 0;
    for (int i = 0; i < ACCUMULATOR_MAX; i++) {
        if (state.items[i].active) active++;
    }
    if (payload.count != (int64_t)state.count ||
        payload.active_count != active ||
        payload.watchdog_alerts != (int64_t)state.watchdog_alerts ||
        payload.threshold_alerts !=
            (int64_t)state.threshold_alerts) {
        return -1;
    }
    return 0;
}

AccumulatorsState* accumulators_module_state(void) {
    return &state;
}

Module* accumulators_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "accumulators", &state, accumulators_init, accumulators_run, accumulators_cleanup);
    }
    return &m;
}
