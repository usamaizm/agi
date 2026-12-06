#include "clock.h"
#include <string.h>
#include <time.h>

#ifdef _WIN32
#include <windows.h>
#endif

static ClockState state = {0};

static long long now_ns_raw(void) {
#ifdef _WIN32
    LARGE_INTEGER freq, count;
    QueryPerformanceFrequency(&freq);
    QueryPerformanceCounter(&count);
    if (freq.QuadPart <= 0) return 0;
    return (long long)(count.QuadPart * 1000000000LL / freq.QuadPart);
#elif defined(__unix__) || defined(__APPLE__) || defined(__linux__)
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (long long)ts.tv_sec * 1000000000LL + (long long)ts.tv_nsec;
#else
    struct timespec ts;
    timespec_get(&ts, TIME_UTC);
    return (long long)ts.tv_sec * 1000000000LL + (long long)ts.tv_nsec;
#endif
}

void clock_init(void* state_ptr) {
    ClockState* s = (ClockState*)state_ptr;
    if (!s) return;
    memset(s, 0, sizeof(ClockState));
    s->init_ms = clock_now_ms();
    s->last_now_ms = s->init_ms;

    /* Measure the smallest positive delta the backend can report. */
    long long best = 0;
    long long prev = now_ns_raw();
    for (int i = 0; i < 1000; i++) {
        long long now = now_ns_raw();
        long long delta = now - prev;
        if (delta > 0 && (best == 0 || delta < best)) best = delta;
        prev = now;
    }
    s->resolution_ns = (long)best;
}

void clock_run(void* state_ptr) {
    ClockState* s = (ClockState*)state_ptr;
    if (!s) return;
    s->last_now_ms = clock_now_ms();
}

void clock_cleanup(void* state_ptr) {
    (void)state_ptr;
}

long clock_now_ns(void) {
    state.call_count++;
    return (long)now_ns_raw();
}

long clock_now_us(void) {
    state.call_count++;
    return (long)(now_ns_raw() / 1000LL);
}

long clock_now_ms(void) {
    state.call_count++;
    return (long)(now_ns_raw() / 1000000LL);
}

long clock_elapsed_ms(long since_ms) {
    long elapsed = clock_now_ms() - since_ms;
    return elapsed < 0 ? 0 : elapsed;
}

int clock_is_monotonic(void) {
#if defined(_WIN32) || defined(__unix__) || defined(__APPLE__) || defined(__linux__)
    return 1;
#else
    return 0;
#endif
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
