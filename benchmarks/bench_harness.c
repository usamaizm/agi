#include "bench_harness.h"

#include <stdlib.h>
#include <string.h>
#include <time.h>

uint64_t bench_now_ns(void) {
#if defined(CLOCK_MONOTONIC)
    struct timespec ts;
    if (clock_gettime(CLOCK_MONOTONIC, &ts) != 0) return 0;
    return (uint64_t)ts.tv_sec * 1000000000ull + (uint64_t)ts.tv_nsec;
#else
    struct timespec ts;
    if (timespec_get(&ts, TIME_UTC) == 0) return 0;
    return (uint64_t)ts.tv_sec * 1000000000ull + (uint64_t)ts.tv_nsec;
#endif
}

static int cmp_u64(const void* a, const void* b) {
    uint64_t x = *(const uint64_t*)a;
    uint64_t y = *(const uint64_t*)b;
    return (x > y) - (x < y);
}

int bench_stats_compute(const uint64_t* samples, size_t count,
                        BenchStats* out) {
    if (!samples || !out || count == 0 || count > BENCH_MAX_SAMPLES)
        return -1;
    uint64_t* sorted = malloc(count * sizeof(*sorted));
    if (!sorted) return -1;
    memcpy(sorted, samples, count * sizeof(*sorted));
    qsort(sorted, count, sizeof(*sorted), cmp_u64);
    long double sum = 0;
    for (size_t i = 0; i < count; i++) sum += (long double)sorted[i];
    BenchStats stats;
    stats.samples = count;
    stats.min_ns = sorted[0];
    stats.max_ns = sorted[count - 1];
    if (count % 2 == 1) {
        stats.median_ns = sorted[count / 2];
    } else {
        /* Overflow-safe midpoint of the two middle values. */
        uint64_t lo = sorted[count / 2 - 1];
        uint64_t hi = sorted[count / 2];
        stats.median_ns = lo + (hi - lo) / 2;
    }
    stats.mean_ns = (double)(sum / (long double)count);
    free(sorted);
    *out = stats;
    return 0;
}

int bench_run(BenchFn fn, void* ctx, size_t warmup, size_t iterations,
              BenchStats* out, uint64_t* sink) {
    if (!fn || !out || !sink || iterations == 0 ||
        iterations > BENCH_MAX_SAMPLES)
        return -1;
    uint64_t* samples = malloc(iterations * sizeof(*samples));
    if (!samples) return -1;
    uint64_t total = 0;
    for (size_t i = 0; i < warmup; i++) total += fn(ctx);
    for (size_t i = 0; i < iterations; i++) {
        uint64_t start = bench_now_ns();
        total += fn(ctx);
        uint64_t end = bench_now_ns();
        samples[i] = end >= start ? end - start : 0;
    }
    BenchStats stats;
    int rc = bench_stats_compute(samples, iterations, &stats);
    free(samples);
    if (rc != 0) return -1;
    *out = stats;
    *sink = total;
    return 0;
}
