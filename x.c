#include "x.h"

#include <limits.h>
#include <string.h>

static XState state = {0};

void x_init(void* state_) {
    XState* xs = (XState*)state_;
    if (!xs) return;
    memset(xs, 0, sizeof(XState));
}

void x_run(void* state_) {
    /* Ticking sets and counts nothing. */
    (void)state_;
}

void x_cleanup(void* state_) {
    x_init(state_);
}

void x_set(XState* xs, int value) {
    if (!xs || xs->calls < 0 || xs->calls >= INT_MAX) return;
    xs->value = value;
    xs->calls++;
}

int x_get(XState* xs) {
    return xs ? xs->value : -1;
}

static int valid_label(const char* label, size_t size) {
    size_t i = 0;
    while (i < size && label[i] != '\0') i++;
    if (i == size) return 0;
    for (i++; i < size; i++) {
        if (label[i] != '\0') return 0;
    }
    return 1;
}

int x_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(XReportMsg)) {
        return -1;
    }
    XReportMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    if (payload.calls < 0 ||
        !valid_label(payload.label, sizeof(payload.label))) {
        return -1;
    }
    state.value = payload.value;
    state.calls = payload.calls;
    memcpy(state.label, payload.label, sizeof(state.label));
    return 0;
}

XState* x_module_state(void) {
    return &state;
}

Module* x_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "x", &state, x_init, x_run, x_cleanup);
    }
    return &m;
}
