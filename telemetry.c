/*
 * telemetry.c — named counters updated by explicit producer calls.
 * The autonomous callback does not synthesize activity or reward;
 * counter values represent only calls to telemetry_inc().
 */
#include "telemetry.h"
#include "memory_safety.h"
#include <limits.h>
#include <string.h>

static TelemetryState state = {0};

void telemetry_init(void* state_ptr) {
    TelemetryState* ts = (TelemetryState*)state_ptr;
    if (!ts) return;
    memset(ts, 0, sizeof(TelemetryState));
}

void telemetry_run(void* state_ptr) {
    /* Counters change only through explicit telemetry_inc() calls. */
    (void)state_ptr;
}

void telemetry_cleanup(void* state_ptr) {
    (void)state_ptr;
}

int telemetry_inc(TelemetryState* ts, const char* name, long delta) {
    /* Over-long names reject rather than truncating into a
     * collision with a distinct counter. */
    if (!ts || !name || !name[0] ||
        strlen(name) >= sizeof(ts->counters[0].name) ||
        ts->counter_count < 0 ||
        ts->counter_count > TELEMETRY_MAX_COUNTERS) {
        return -1;
    }
    for (int i = 0; i < ts->counter_count; i++) {
        if (strcmp(ts->counters[i].name, name) == 0) {
            long value = ts->counters[i].value;
            if ((delta > 0 && value > LONG_MAX - delta) ||
                (delta < 0 && value < LONG_MIN - delta)) {
                return -1; /* overflow: state untouched */
            }
            ts->counters[i].value = value + delta;
            return 0;
        }
    }
    if (ts->counter_count >= TELEMETRY_MAX_COUNTERS) return -1;
    TelemetryCounter* c = &ts->counters[ts->counter_count];
    memset(c, 0, sizeof(*c));
    safe_strcpy(c->name, name, sizeof(c->name));
    c->value = delta;
    ts->counter_count++;
    return 0;
}

long telemetry_get(TelemetryState* ts, const char* name) {
    if (!ts || !name) return 0;
    for (int i = 0; i < ts->counter_count; i++) {
        if (strcmp(ts->counters[i].name, name) == 0) return ts->counters[i].value;
    }
    return 0;
}

/* Zero-padded fixed field: nonempty, NUL-terminated, all padding
 * after the terminator is zero. */
static int telemetry_padded_field(const char* field, size_t size) {
    size_t len = 0;
    while (len < size && field[len] != '\0') len++;
    if (len == 0 || len == size) return 0;
    for (size_t i = len + 1; i < size; i++) {
        if (field[i] != '\0') return 0;
    }
    return 1;
}

int telemetry_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(TelemetryCounterMsg)) {
        return -1;
    }
    TelemetryCounterMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    if (!telemetry_padded_field(payload.name, sizeof(payload.name)) ||
        payload.delta > (int64_t)LONG_MAX ||
        payload.delta < (int64_t)LONG_MIN) {
        return -1;
    }
    return telemetry_inc(&state, payload.name, (long)payload.delta);
}

TelemetryState* telemetry_module_state(void) {
    return &state;
}

Module* telemetry_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "telemetry", &state, telemetry_init, telemetry_run, telemetry_cleanup);
    }
    return &m;
}
