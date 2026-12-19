#include "unused.h"
#include <limits.h>
#include <string.h>

static UnusedState unused_state = {0};

static int unused_padded_label(const char* field, size_t size,
                               int allow_empty) {
    size_t i = 0;
    while (i < size && field[i] != '\0') i++;
    if (i == size || (i == 0 && !allow_empty)) return 0;
    for (i++; i < size; i++) {
        if (field[i] != '\0') return 0;
    }
    return 1;
}

static int unused_scaled(int x, int factor) {
    if (x > INT_MAX / factor) return INT_MAX;
    if (x < INT_MIN / factor) return INT_MIN;
    return x * factor;
}

int unused_referenced_fn(int x) {
    return unused_scaled(x, 2);
}

UNUSED static int unused_static_fn(int x) {
    return unused_scaled(x, 3);
}

USED static int used_in_linker_fn(int x) {
    return unused_scaled(x, 4);
}

void unused_init(void* state) {
    if (state) memset(state, 0, sizeof(UnusedState));
}

void unused_run(void* state) {
    /* Ticking declares and references nothing. */
    (void)state;
}

void unused_cleanup(void* state) {
    unused_init(state);
}

int unused_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(UnusedReportMsg)) {
        return -1;
    }
    UnusedReportMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    if (payload.unreferenced_count < 0 ||
        payload.referenced_count < 0 ||
        payload.total_decls < 0 ||
        payload.unreferenced_count >
            INT_MAX - payload.referenced_count ||
        payload.total_decls != payload.unreferenced_count +
                                   payload.referenced_count ||
        !unused_padded_label(payload.last_label,
                             sizeof(payload.last_label),
                             payload.total_decls == 0) ||
        (payload.total_decls == 0 &&
         payload.last_label[0] != '\0')) {
        return -1;
    }
    memset(&unused_state, 0, sizeof(unused_state));
    unused_state.unreferenced_count = payload.unreferenced_count;
    unused_state.referenced_count = payload.referenced_count;
    unused_state.total_decls = payload.total_decls;
    memcpy(unused_state.last_label, payload.last_label,
           sizeof(unused_state.last_label));
    return 0;
}

UnusedState* unused_module_state(void) {
    return &unused_state;
}

Module* unused_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "unused", &unused_state,
                      unused_init, unused_run, unused_cleanup);
    }
    return &m;
}
