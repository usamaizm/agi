#include "clock.h"
#include <string.h>
#include <time.h>

#ifdef _WIN32
#include <windows.h>
#endif

static ClockState state = {0};

static int64_t now_ns_raw(void) {
#ifdef _WIN32
    LARGE_INTEGER freq, count;
    QueryPerformanceFrequency(&freq);
    QueryPerformanceCounter(&count);
    if (freq.QuadPart <= 0) return 0;
    const int64_t whole_seconds = count.QuadPart / freq.QuadPart;
    const int64_t remainder = count.QuadPart % freq.QuadPart;
    return whole_seconds * INT64_C(1000000000) +
           remainder * INT64_C(1000000000) / freq.QuadPart;
#elif defined(__unix__) || defined(__APPLE__) || defined(__linux__)
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (int64_t)ts.tv_sec * INT64_C(1000000000) + (int64_t)ts.tv_nsec;
#else
    struct timespec ts;
    timespec_get(&ts, TIME_UTC);
    return (int64_t)ts.tv_sec * INT64_C(1000000000) + (int64_t)ts.tv_nsec;
#endif
}

void clock_init(void* state_ptr) {
    ClockState* s = (ClockState*)state_ptr;
    if (!s) return;
    memset(s, 0, sizeof(ClockState));
    s->init_ms = clock_now_ms();
    s->last_now_ms = s->init_ms;

    /* Measure the smallest positive delta the backend can report. */
    int64_t best = 0;
    int64_t prev = now_ns_raw();
    for (int i = 0; i < 1000; i++) {
        int64_t now = now_ns_raw();
        int64_t delta = now - prev;
        if (delta > 0 && (best == 0 || delta < best)) best = delta;
        prev = now;
    }
    s->resolution_ns = best;
}

void clock_run(void* state_ptr) {
    ClockState* s = (ClockState*)state_ptr;
    if (!s) return;
    s->last_now_ms = clock_now_ms();
}

void clock_cleanup(void* state_ptr) {
    (void)state_ptr;
}

int64_t clock_now_ns(void) {
    state.call_count++;
    return now_ns_raw();
}

int64_t clock_now_us(void) {
    state.call_count++;
    return now_ns_raw() / INT64_C(1000);
}

int64_t clock_now_ms(void) {
    state.call_count++;
    return now_ns_raw() / INT64_C(1000000);
}

int64_t clock_elapsed_ms(int64_t since_ms) {
    int64_t elapsed = clock_now_ms() - since_ms;
    return elapsed < 0 ? 0 : elapsed;
}

int clock_is_monotonic(void) {
#if defined(_WIN32) || defined(__unix__) || defined(__APPLE__) || defined(__linux__)
    return 1;
#else
    return 0;
#endif
}

static int clock_handle_command(const Message* msg) {
    if (msg->is_remote || msg->size != sizeof(ClockCmdMsg)) return -1;
    ClockCmdMsg p;
    memcpy(&p, msg->data, sizeof(p));
    if (p.magic != CLOCK_CMD_MAGIC || p.reserved != 0) return -1;
    switch (p.op) {
    case CLOCK_CMD_SAMPLE:
        state.last_now_ms = clock_now_ms();
        return 0;
    case CLOCK_CMD_QUERY_MONOTONIC:
        return clock_is_monotonic() ? 0 : -1;
    case CLOCK_CMD_QUERY_ELAPSED: {
        if (state.init_ms == 0) return -1; /* never initialized */
        int64_t now = clock_now_ms();
        if (now < state.init_ms) return -1;
        state.last_now_ms = now;
        return 0;
    }
    default:
        return -1;
    }
}

int clock_handle_message(const Message* msg) {
    if (msg && msg->type == MSG_REQUEST) return clock_handle_command(msg);
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(ClockSampleMsg)) {
        return -1;
    }
    ClockSampleMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    if (payload.reserved != 0) return -1;
    state.last_now_ms = clock_now_ms();
    return 0;
}

ClockState* clock_module_state(void) {
    return &state;
}

Module* clock_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "clock", &state, clock_init, clock_run, clock_cleanup);
    }
    return &m;
}
