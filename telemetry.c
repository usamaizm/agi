#include "telemetry.h"
#include "context.h"
#include <string.h>
#include <stdlib.h>

static TelemetryState state = {0};

void telemetry_init(void* state_ptr) {
    TelemetryState* ts = (TelemetryState*)state_ptr;
    if (!ts) return;
    memset(ts, 0, sizeof(TelemetryState));
}

void telemetry_run(void* state_ptr) {
    TelemetryState* ts = (TelemetryState*)state_ptr;
    SystemContext* ctx = agi_context();
    if (!ts || !ctx) return;
    if (ts->counter_count > 0 && rand() % 100 < 20) {
        ts->counters[rand() % ts->counter_count].value++;
        emit_action(ctx, ACTION_REWARD, 0.01f, 0);
    }
}

void telemetry_cleanup(void* state_ptr) {
    (void)state_ptr;
}

static TelemetryCounter* telemetry_find_or_add(TelemetryState* ts, const char* name) {
    if (!ts || !name) return NULL;
    for (int i = 0; i < ts->counter_count; i++) {
        if (strcmp(ts->counters[i].name, name) == 0) return &ts->counters[i];
    }
    if (ts->counter_count >= TELEMETRY_MAX_COUNTERS) return NULL;
    TelemetryCounter* c = &ts->counters[ts->counter_count++];
    strncpy(c->name, name, sizeof(c->name) - 1);
    c->name[sizeof(c->name) - 1] = '\0';
    c->value = 0;
    return c;
}

int telemetry_inc(TelemetryState* ts, const char* name, long delta) {
    TelemetryCounter* c = telemetry_find_or_add(ts, name);
    if (!c) return -1;
    c->value += delta;
    return 0;
}

long telemetry_get(TelemetryState* ts, const char* name) {
    if (!ts || !name) return 0;
    for (int i = 0; i < ts->counter_count; i++) {
        if (strcmp(ts->counters[i].name, name) == 0) return ts->counters[i].value;
    }
    return 0;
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

