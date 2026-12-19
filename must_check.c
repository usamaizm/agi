#include "must_check.h"
#include <limits.h>
#include <string.h>

static MustCheckState state = {0};

int must_check_compute(int a, int b) {
    long long result = (long long)a * b + a + b;
    if (result > INT_MAX) return INT_MAX;
    if (result < INT_MIN) return INT_MIN;
    return (int)result;
}

int must_check_validate(const char* input) {
    if (!input || input[0] == '\0') return -1;
    size_t len = strlen(input);
    return len > (size_t)INT_MAX ? INT_MAX : (int)len;
}

int must_check_allocate(int size) {
    return size > 0 ? size : -1;
}

void must_check_init(void* state_ptr) {
    if (state_ptr) memset(state_ptr, 0, sizeof(MustCheckState));
}

void must_check_run(void* state_ptr) {
    /* Ticking calls and checks nothing. */
    (void)state_ptr;
}

void must_check_cleanup(void* state_ptr) {
    must_check_init(state_ptr);
}

int must_check_used_count(MustCheckState* ms) {
    if (!ms || ms->results_used < 0) return -1;
    return ms->results_used;
}

int must_check_ignored_count(MustCheckState* ms) {
    if (!ms || ms->results_ignored < 0) return -1;
    return ms->results_ignored;
}

int must_check_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(MustCheckReportMsg)) {
        return -1;
    }
    MustCheckReportMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    if (payload.calls_made < 0 || payload.results_used < 0 ||
        payload.results_ignored < 0 ||
        payload.results_used > INT_MAX - payload.results_ignored ||
        payload.calls_made !=
            payload.results_used + payload.results_ignored ||
        (payload.calls_made == 0 && payload.last_result != 0)) {
        return -1;
    }
    memset(&state, 0, sizeof(state));
    state.calls_made = payload.calls_made;
    state.results_used = payload.results_used;
    state.results_ignored = payload.results_ignored;
    state.last_result = payload.last_result;
    return 0;
}

MustCheckState* must_check_module_state(void) {
    return &state;
}

Module* must_check_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "must_check", &state,
                      must_check_init, must_check_run,
                      must_check_cleanup);
    }
    return &m;
}
