#include "../benchmarks/bench_harness.h"

#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

static uint64_t counter_fn(void* ctx) {
    uint64_t* n = ctx;
    *n += 1;
    return *n;
}

int main(void) {
    /* Stats: exact min/median/mean/max, input not mutated. */
    uint64_t odd[] = {30, 10, 20};
    BenchStats s;
    assert(bench_stats_compute(odd, 3, &s) == 0);
    assert(s.samples == 3 && s.min_ns == 10 && s.median_ns == 20);
    assert(s.max_ns == 30 && fabs(s.mean_ns - 20.0) < 1e-9);
    assert(odd[0] == 30 && odd[1] == 10 && odd[2] == 20);

    uint64_t even[] = {40, 10, 30, 20};
    assert(bench_stats_compute(even, 4, &s) == 0);
    assert(s.median_ns == 25 && fabs(s.mean_ns - 25.0) < 1e-9);

    uint64_t one[] = {7};
    assert(bench_stats_compute(one, 1, &s) == 0);
    assert(s.min_ns == 7 && s.median_ns == 7 && s.max_ns == 7);

    /* Fail-closed: outputs untouched on bad input. */
    BenchStats guard;
    memset(&guard, 0xA5, sizeof(guard));
    BenchStats before = guard;
    assert(bench_stats_compute(NULL, 1, &guard) == -1);
    assert(bench_stats_compute(one, 0, &guard) == -1);
    assert(bench_stats_compute(one, BENCH_MAX_SAMPLES + 1, &guard) == -1);
    assert(bench_stats_compute(one, 1, NULL) == -1);
    assert(memcmp(&guard, &before, sizeof(guard)) == 0);

    /* Runner: warmup + iterations all execute, sink folds returns. */
    uint64_t n = 0, sink = 0;
    assert(bench_run(counter_fn, &n, 5, 10, &s, &sink) == 0);
    assert(n == 15 && s.samples == 10);
    assert(sink == 120); /* 1+2+...+15 */
    assert(s.min_ns <= s.median_ns && s.median_ns <= s.max_ns);
    assert(s.mean_ns >= (double)s.min_ns &&
           s.mean_ns <= (double)s.max_ns);

    /* Runner fail-closed. */
    assert(bench_run(NULL, NULL, 0, 1, &s, &sink) == -1);
    assert(bench_run(counter_fn, &n, 0, 0, &s, &sink) == -1);
    assert(bench_run(counter_fn, &n, 0, BENCH_MAX_SAMPLES + 1, &s,
                     &sink) == -1);
    assert(bench_run(counter_fn, &n, 0, 1, NULL, &sink) == -1);
    assert(bench_run(counter_fn, &n, 0, 1, &s, NULL) == -1);
    assert(n == 15); /* nothing ran on rejected calls */

    assert(bench_now_ns() > 0);
    printf("test_bench_harness: OK\n");
    return 0;
}
