#ifndef PARALLEL_H
#define PARALLEL_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/*
 * Parallelization runtime: a bounded work queue with a worker pool.
 *
 * Infrastructure beside node_bus, not a registered module; no
 * production caller yet. Work items are caller callbacks that return
 * 0 on success and nonzero on failure. Every accepted item runs
 * exactly once; a full queue rejects (backpressure) instead of
 * growing or dropping silently; submission after shutdown is
 * rejected. Shutdown either drains queued work or cancels queued
 * (not yet running) work, and the cancelled count is reported --
 * nothing disappears uncounted.
 *
 * Callbacks run on worker threads and must be thread-safe with
 * respect to their own arguments. A callback must not submit to or
 * shut down its own pool (that would deadlock or strand work);
 * nested parallelism uses a separate pool.
 */

#define PARALLEL_MAX_WORKERS 64
#define PARALLEL_MAX_CAPACITY 65536

typedef enum {
    PARALLEL_OK = 0,
    PARALLEL_ERR_INVALID = -1,  /* NULL pool/fn, bad sizes */
    PARALLEL_ERR_FULL = -2,     /* queue at capacity: backpressure */
    PARALLEL_ERR_CLOSED = -3,   /* shutdown begun; not accepted */
    PARALLEL_ERR_SYSTEM = -4    /* thread/mutex creation failed */
} ParallelStatus;

typedef int (*ParallelFn)(void *arg);

typedef struct ParallelPool ParallelPool;

typedef struct {
    uint64_t submitted;  /* accepted items */
    uint64_t completed;  /* ran and returned 0 */
    uint64_t failed;     /* ran and returned nonzero */
    uint64_t cancelled;  /* queued at cancel-shutdown, never ran */
    uint64_t rejected;   /* full/closed submissions */
    size_t queued;       /* waiting now */
    size_t running;      /* executing now */
    size_t workers;
    size_t capacity;
} ParallelStats;

/* workers in [1, PARALLEL_MAX_WORKERS], capacity (queued items) in
 * [1, PARALLEL_MAX_CAPACITY]. On failure *out is NULL. */
ParallelStatus parallel_pool_create(size_t workers, size_t capacity,
                                    ParallelPool **out);

/* Queue fn(arg). On success *id_out (if non-NULL) receives a
 * monotonically increasing id starting at 1. */
ParallelStatus parallel_submit(ParallelPool *pool, ParallelFn fn,
                               void *arg, uint64_t *id_out);

/* Block until the queue is empty and nothing is running.
 * Returns PARALLEL_OK, or ERR_INVALID for NULL. */
ParallelStatus parallel_wait_idle(ParallelPool *pool);

void parallel_stats(const ParallelPool *pool, ParallelStats *out);

/* Stop accepting work, optionally cancel queued items, join all
 * workers, free the pool. Running items always finish. Safe with
 * NULL. After this call the pool pointer is invalid. */
void parallel_pool_shutdown(ParallelPool *pool, bool cancel_queued);

/* Deterministic parallel map over [0, n): splits into at most
 * `chunks` contiguous ranges (chunks==0 means one per worker),
 * runs fn(arg, begin, end) for each non-empty range on the pool,
 * waits for all, and reports how many ranges returned nonzero in
 * *failed_ranges_out (if non-NULL). Ranges are exact and disjoint
 * and cover [0, n) regardless of completion order. n==0 is a
 * no-op success. Submission failure (full queue) is reported and
 * already-submitted ranges still run to completion. */
typedef int (*ParallelRangeFn)(void *arg, size_t begin, size_t end);
ParallelStatus parallel_for(ParallelPool *pool, size_t n, size_t chunks,
                            ParallelRangeFn fn, void *arg,
                            size_t *failed_ranges_out);

#endif
