#ifndef AGI_BENCH_HARNESS_H
#define AGI_BENCH_HARNESS_H

/* Local benchmark harness: reproducible timing of named workloads.
 *
 * Honest limits: these are wall-clock timings of specific local
 * workloads on one machine at one moment. They measure how long
 * the named code paths take; they are not capability scores, not
 * generalization evidence, and not comparable across machines
 * without the environment record the runner prints alongside.
 * See docs/BENCHMARKS.md for methodology.
 */

#include <stddef.h>
#include <stdint.h>

#define BENCH_MAX_SAMPLES 100000

typedef struct {
    size_t samples;
    uint64_t min_ns;
    uint64_t median_ns;
    double mean_ns;
    uint64_t max_ns;
} BenchStats;

/* Monotonic clock in nanoseconds; 0 only if the clock fails. */
uint64_t bench_now_ns(void);

/* Compute min/median/mean/max over samples (copied, not mutated).
 * Returns 0 on success, -1 fail-closed on NULL/empty/oversized
 * input with *out untouched. Median of an even count is the mean
 * of the two middle values, truncated to whole nanoseconds. */
int bench_stats_compute(const uint64_t* samples, size_t count,
                        BenchStats* out);

/* One workload invocation. Returns a checksum contribution so the
 * measured work cannot be optimized away; the runner folds every
 * return value into a printed sink. */
typedef uint64_t (*BenchFn)(void* ctx);

/* Run fn warmup times untimed, then iterations times timed
 * individually (per-iteration samples, not one bulk average, so
 * median/min/max are real). Total sink accumulates every return
 * value, warmup included. Returns 0 on success, -1 fail-closed
 * on bad input (NULL fn/out, zero iterations, iterations above
 * BENCH_MAX_SAMPLES) with outputs untouched. */
int bench_run(BenchFn fn, void* ctx, size_t warmup, size_t iterations,
              BenchStats* out, uint64_t* sink);

#endif
