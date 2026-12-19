#include "path_hint.h"
#include <limits.h>
#include <stdio.h>
#include <string.h>

static PathHintState state = {0};

int path_hot_compute(int x) {
    long long shifted = (long long)x + 1;
    long long result = shifted * shifted;
    return result > INT_MAX ? INT_MAX : (int)result;
}

int path_cold_error(const char* msg) {
    if (msg) {
        fprintf(stderr, "[path_hint] COLD error path: %s\n", msg);
    }
    return -1;
}

int path_noinline_slow(int x) {
    if (x <= 0) return 0;
    long long result = (long long)x * (x - 1) / 2;
    return result > INT_MAX ? INT_MAX : (int)result;
}

void path_hint_init(void* state_ptr) {
    if (state_ptr) memset(state_ptr, 0, sizeof(PathHintState));
}

void path_hint_run(void* state_ptr) {
    /* Ticking takes no path, hot or cold. */
    (void)state_ptr;
}

void path_hint_cleanup(void* state_ptr) {
    path_hint_init(state_ptr);
}

int path_hint_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(PathHintReportMsg)) {
        return -1;
    }
    PathHintReportMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    int no_calls = payload.hot_calls == 0 &&
                   payload.cold_calls == 0 &&
                   payload.inline_calls == 0 &&
                   payload.noinline_calls == 0;
    if (payload.hot_calls < 0 || payload.cold_calls < 0 ||
        payload.inline_calls < 0 ||
        payload.noinline_calls < 0 ||
        (no_calls && payload.last_value != 0)) {
        return -1;
    }
    memset(&state, 0, sizeof(state));
    state.hot_calls = payload.hot_calls;
    state.cold_calls = payload.cold_calls;
    state.inline_calls = payload.inline_calls;
    state.noinline_calls = payload.noinline_calls;
    state.last_value = payload.last_value;
    return 0;
}

PathHintState* path_hint_module_state(void) {
    return &state;
}

Module* path_hint_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "path_hint", &state,
                      path_hint_init, path_hint_run,
                      path_hint_cleanup);
    }
    return &m;
}
