#include "dispatch.h"
#include "memory_safety.h"
#include <limits.h>
#include <string.h>

static DispatchState state = {0};

static int dispatch_type_valid(int type) {
    return type >= DISPATCH_INT && type <= DISPATCH_CUSTOM;
}

/* Text NUL-terminated within the field, zero-padded past
 * the NUL, and nonempty. */
static int dispatch_padded_field(const char* field, size_t size) {
    size_t i = 0;
    while (i < size && field[i] != '\0') i++;
    if (i == size || i == 0) return 0;
    for (i++; i < size; i++) {
        if (field[i] != '\0') return 0;
    }
    return 1;
}

void dispatch_init(void* state_ptr) {
    if (state_ptr) memset(state_ptr, 0, sizeof(DispatchState));
}

void dispatch_run(void* state_ptr) {
    /* Ticking dispatches nothing. */
    (void)state_ptr;
}

void dispatch_cleanup(void* state_ptr) {
    if (state_ptr) memset(state_ptr, 0, sizeof(DispatchState));
}

int dispatch_register(DispatchState* ds, int type, const char* port, DispatchHandler handler) {
    if (!ds || !dispatch_type_valid(type) || !port ||
        port[0] == '\0' || strlen(port) >= DISPATCH_PORT_MAX ||
        !handler || ds->entry_count < 0 ||
        ds->entry_count > DISPATCH_TABLE_SIZE) {
        return -1;
    }
    for (int i = 0; i < ds->entry_count; i++) {
        if (ds->entries[i].type == type &&
            strcmp(ds->entries[i].port, port) == 0) {
            if (ds->entries[i].handler) return -1;
            ds->entries[i].handler = handler;
            return 0;
        }
    }
    if (ds->entry_count >= DISPATCH_TABLE_SIZE) return -1;
    DispatchEntry* e = &ds->entries[ds->entry_count];
    memset(e, 0, sizeof(*e));
    e->type = type;
    safe_strcpy(e->port, port, sizeof(e->port));
    e->handler = handler;
    ds->entry_count++;
    return 0;
}

int dispatch_route(DispatchState* ds, int type, const char* port, void* data, int size, void* user_data) {
    if (!ds || !dispatch_type_valid(type) || !port ||
        size < 0 || (size > 0 && !data)) {
        return -1;
    }
    for (int i = 0; i < ds->entry_count; i++) {
        DispatchEntry* e = &ds->entries[i];
        if (e->type == type && strcmp(e->port, port) == 0) {
            if (!e->handler) return -1;
            if (ds->dispatched_count < INT_MAX) {
                ds->dispatched_count++;
            }
            ds->last_type = type;
            return e->handler(type, data, size, user_data);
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
    if (!str) return -1;
    return dispatch_route(ds, DISPATCH_STRING, port, str,
                          (int)strlen(str), NULL);
}

int dispatch_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(DispatchReportMsg)) {
        return -1;
    }
    DispatchReportMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    if (!dispatch_type_valid(payload.type) ||
        !dispatch_padded_field(payload.port, sizeof(payload.port)) ||
        state.entry_count < 0 ||
        state.entry_count >= DISPATCH_TABLE_SIZE) {
        return -1;
    }
    for (int i = 0; i < state.entry_count; i++) {
        if (state.entries[i].type == payload.type &&
            strcmp(state.entries[i].port, payload.port) == 0) {
            return -1;
        }
    }
    DispatchEntry* e = &state.entries[state.entry_count];
    memset(e, 0, sizeof(*e));
    e->type = payload.type;
    safe_strcpy(e->port, payload.port, sizeof(e->port));
    e->handler = NULL;
    state.entry_count++;
    return 0;
}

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
