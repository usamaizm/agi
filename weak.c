#include "weak.h"
#include "memory_safety.h"
#include <limits.h>
#include <string.h>

static WeakState weak_state = {0};

static int weak_padded_symbol(const char* field, size_t size,
                              int allow_empty) {
    size_t i = 0;
    while (i < size && field[i] != '\0') i++;
    if (i == size || (i == 0 && !allow_empty)) return 0;
    for (i++; i < size; i++) {
        if (field[i] != '\0') return 0;
    }
    return 1;
}

#ifdef __GNUC__

int WEAK weak_default_handler(const char* msg) {
    (void)msg;
    return -1;
}

void weak_install(WeakState* ws, const char* symbol) {
    if (!ws || !symbol || symbol[0] == '\0' ||
        strlen(symbol) >= sizeof(ws->last_symbol) ||
        ws->override_count < 0 ||
        ws->override_count >= INT_MAX) {
        return;
    }
    ws->override_count++;
    memset(ws->last_symbol, 0, sizeof(ws->last_symbol));
    safe_strcpy(ws->last_symbol, symbol, sizeof(ws->last_symbol));
}

int weak_call_default(WeakState* ws, const char* msg) {
    if (ws && ws->default_count >= 0 &&
        ws->default_count < INT_MAX) {
        ws->default_count++;
    }
    return weak_default_handler(msg);
}

int weak_get_count(WeakState* ws) {
    if (!ws || ws->default_count < 0) return -1;
    return ws->default_count;
}

#endif

void weak_init(void* state) {
    if (state) memset(state, 0, sizeof(WeakState));
}

void weak_run(void* state) {
    /* Ticking installs and calls nothing. */
    (void)state;
}

void weak_cleanup(void* state) {
    weak_init(state);
}

int weak_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(WeakReportMsg)) {
        return -1;
    }
    WeakReportMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    int no_override = payload.override_count == 0;
    if (payload.override_count < 0 ||
        payload.default_count < 0 ||
        !weak_padded_symbol(payload.last_symbol,
                            sizeof(payload.last_symbol),
                            no_override) ||
        (no_override && payload.last_symbol[0] != '\0')) {
        return -1;
    }
    memset(&weak_state, 0, sizeof(weak_state));
    weak_state.override_count = payload.override_count;
    weak_state.default_count = payload.default_count;
    memcpy(weak_state.last_symbol, payload.last_symbol,
           sizeof(weak_state.last_symbol));
    return 0;
}

WeakState* weak_module_state(void) {
    return &weak_state;
}

Module* weak_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "weak", &weak_state, weak_init,
                      weak_run, weak_cleanup);
    }
    return &m;
}
