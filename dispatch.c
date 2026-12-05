#include "dispatch.h"
#include "context.h"
#include "memory_safety.h"
#include <string.h>
#include <time.h>
#include <stdlib.h>

void dispatch_init(void* state) {
    DispatchState* ds = (DispatchState*)state;
    ds->entry_count = 0;
    ds->dispatched_count = 0;
    ds->last_type = 0;
}

void dispatch_run(void* state) {
    DispatchState* ds = (DispatchState*)state;
    SystemContext* ctx = agi_context();
    if (!ds || !ctx) return;

    if (ds->entry_count > 0 && (rand() % 100) < 15) {
        ds->dispatched_count++;
        emit_action(ctx, 1, 0.1f, 51);
    }
}

void dispatch_cleanup(void* state) {
    (void)state;
}

int dispatch_register(DispatchState* ds, int type, const char* port, DispatchHandler handler) {
    if (!ds || !port || !handler) return -1;
    if (ds->entry_count >= DISPATCH_TABLE_SIZE) return -1;
    DispatchEntry* e = &ds->entries[ds->entry_count];
    e->type = type;
    strncpy(e->port, port, DISPATCH_PORT_MAX - 1);
    e->port[DISPATCH_PORT_MAX - 1] = '\0';
    e->handler = handler;
    ds->entry_count++;
    return 0;
}

int dispatch_route(DispatchState* ds, int type, const char* port, void* data, int size, void* user_data) {
    if (!ds || !port) return -1;
    for (int i = 0; i < ds->entry_count; i++) {
        DispatchEntry* e = &ds->entries[i];
        if (e->type == type && strcmp(e->port, port) == 0) {
            ds->dispatched_count++;
            ds->last_type = type;
            if (e->handler) {
                return e->handler(type, data, size, user_data);
            }
            return 0;
        }
    }
    return -1;
}

int dispatch_int(DispatchState* ds, const char* port, int val) {
    return dispatch_route(ds, DISPATCH_INT, port, &val, sizeof(val), NULL);
}

int dispatch_float(DispatchState* ds, const char* port, float val) {
    return dispatch_route(ds, DISPATCH_FLOAT, port, &val, sizeof(val), NULL);
}

int dispatch_str(DispatchState* ds, const char* port, char* str) {
    int len = str ? (int)strlen(str) : 0;
    return dispatch_route(ds, DISPATCH_STRING, port, str, len, NULL);
}

static DispatchState state = {0};

DispatchState* dispatch_module_state(void) {
    return &state;
}

Module* dispatch_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "dispatch", &state, dispatch_init, dispatch_run, dispatch_cleanup);
    }
    return &m;
}
