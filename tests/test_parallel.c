#include "parallel.h"

#include <assert.h>
#include <stdatomic.h>
#include <stdio.h>
#include <string.h>

static atomic_int counter;
static int bump(void *arg) {
    (void)arg;
    atomic_fetch_add(&counter, 1);
    return 0;
}
static int fail_fn(void *arg) { (void)arg; return 7; }

/* Gate: blocks until released, to fill the queue deterministically. */
static atomic_int gate_open;
static atomic_int gate_entered;
static int gated(void *arg) {
    (void)arg;
    atomic_fetch_add(&gate_entered, 1);
    while (!atomic_load(&gate_open)) { /* spin: test-only */ }
    return 0;
}

static int sum_range(void *arg, size_t begin, size_t end) {
    long *slots = (long *)arg;
    for (size_t i = begin; i < end; i++) slots[i] = (long)i * 2;
    return 0;
}
static ParallelPool *victim;
static int shutdown_victim(void *arg) {
    (void)arg;
    parallel_pool_shutdown(victim, true);
    return 0;
}
static int fail_range(void *arg, size_t begin, size_t end) {
    (void)arg; (void)end;
    return begin == 0 ? 1 : 0;
}

int main(void) {
    ParallelPool *pool = NULL;
    assert(parallel_pool_create(0, 8, &pool) == PARALLEL_ERR_INVALID);
    assert(pool == NULL);
    assert(parallel_pool_create(4, 0, &pool) == PARALLEL_ERR_INVALID);
    assert(parallel_pool_create(PARALLEL_MAX_WORKERS + 1, 8, &pool)
           == PARALLEL_ERR_INVALID);
    assert(parallel_pool_create(4, 8, NULL) == PARALLEL_ERR_INVALID);
    assert(parallel_submit(NULL, bump, NULL, NULL) == PARALLEL_ERR_INVALID);
    assert(parallel_wait_idle(NULL) == PARALLEL_ERR_INVALID);
    parallel_pool_shutdown(NULL, false); /* safe */

    /* Exactly-once under contention + monotonic ids + failure count. */
    assert(parallel_pool_create(4, 512, &pool) == PARALLEL_OK);
    atomic_store(&counter, 0);
    uint64_t prev = 0;
    for (int i = 0; i < 200; i++) {
        uint64_t id = 0;
        assert(parallel_submit(pool, bump, NULL, &id) == PARALLEL_OK);
        assert(id == prev + 1);
        prev = id;
    }
    for (int i = 0; i < 5; i++)
        assert(parallel_submit(pool, fail_fn, NULL, NULL) == PARALLEL_OK);
    assert(parallel_submit(pool, NULL, NULL, NULL) == PARALLEL_ERR_INVALID);
    assert(parallel_wait_idle(pool) == PARALLEL_OK);
    assert(atomic_load(&counter) == 200);
    ParallelStats st;
    parallel_stats(pool, &st);
    assert(st.submitted == 205 && st.completed == 200 && st.failed == 5);
    assert(st.cancelled == 0 && st.rejected == 0);
    assert(st.queued == 0 && st.running == 0 && st.workers == 4);
    /* Accounting invariant: submitted == completed+failed+cancelled
     * once idle. */
    assert(st.submitted == st.completed + st.failed + st.cancelled);
    parallel_pool_shutdown(pool, false);

    /* Backpressure: 1 worker gated, capacity 2 -> third queued item
     * rejected FULL, counted, never runs. */
    assert(parallel_pool_create(1, 2, &pool) == PARALLEL_OK);
    atomic_store(&gate_open, 0);
    atomic_store(&gate_entered, 0);
    atomic_store(&counter, 0);
    assert(parallel_submit(pool, gated, NULL, NULL) == PARALLEL_OK);
    while (!atomic_load(&gate_entered)) { }
    assert(parallel_submit(pool, bump, NULL, NULL) == PARALLEL_OK);
    assert(parallel_submit(pool, bump, NULL, NULL) == PARALLEL_OK);
    assert(parallel_submit(pool, bump, NULL, NULL) == PARALLEL_ERR_FULL);
    parallel_stats(pool, &st);
    assert(st.rejected == 1 && st.queued == 2 && st.running == 1);
    atomic_store(&gate_open, 1);
    assert(parallel_wait_idle(pool) == PARALLEL_OK);
    assert(atomic_load(&counter) == 2); /* rejected item never ran */
    parallel_pool_shutdown(pool, false);

    /* Cancel shutdown, deterministic: a helper pool thread calls
     * shutdown(cancel) while the victim worker is gated; queued
     * items are counted cancelled (visible via stats) before the
     * gate opens; the running item then finishes. */
    assert(parallel_pool_create(1, 8, &pool) == PARALLEL_OK);
    victim = pool;
    atomic_store(&gate_open, 0);
    atomic_store(&gate_entered, 0);
    atomic_store(&counter, 0);
    assert(parallel_submit(pool, gated, NULL, NULL) == PARALLEL_OK);
    while (!atomic_load(&gate_entered)) { }
    for (int i = 0; i < 3; i++)
        assert(parallel_submit(pool, bump, NULL, NULL) == PARALLEL_OK);
    ParallelPool *helper = NULL;
    assert(parallel_pool_create(1, 4, &helper) == PARALLEL_OK);
    assert(parallel_submit(helper, shutdown_victim, NULL, NULL) == PARALLEL_OK);
    for (;;) {
        parallel_stats(pool, &st);
        if (st.cancelled == 3) break;
    }
    assert(st.queued == 0 && st.running == 1);
    /* Closed: further submissions rejected and counted. */
    assert(parallel_submit(pool, bump, NULL, NULL) == PARALLEL_ERR_CLOSED);
    atomic_store(&gate_open, 1);
    assert(parallel_wait_idle(helper) == PARALLEL_OK);
    parallel_pool_shutdown(helper, false);
    assert(atomic_load(&counter) == 0); /* cancelled items never ran */

    /* Drain shutdown runs everything queued. */
    assert(parallel_pool_create(2, 64, &pool) == PARALLEL_OK);
    atomic_store(&counter, 0);
    for (int i = 0; i < 50; i++)
        assert(parallel_submit(pool, bump, NULL, NULL) == PARALLEL_OK);
    parallel_pool_shutdown(pool, false); /* drain */
    assert(atomic_load(&counter) == 50);

    /* parallel_for: exact disjoint coverage, uneven split. */
    assert(parallel_pool_create(4, 64, &pool) == PARALLEL_OK);
    long slots[1000];
    memset(slots, -1, sizeof(slots));
    size_t failed = 99;
    assert(parallel_for(pool, 1000, 7, sum_range, slots, &failed)
           == PARALLEL_OK);
    assert(failed == 0);
    for (size_t i = 0; i < 1000; i++) assert(slots[i] == (long)i * 2);
    /* chunks==0 -> per-worker; chunks>n clamps; n==0 no-op. */
    memset(slots, -1, sizeof(slots));
    assert(parallel_for(pool, 10, 0, sum_range, slots, NULL) == PARALLEL_OK);
    for (size_t i = 0; i < 10; i++) assert(slots[i] == (long)i * 2);
    assert(parallel_for(pool, 3, 100, sum_range, slots, NULL) == PARALLEL_OK);
    assert(parallel_for(pool, 0, 4, sum_range, slots, &failed) == PARALLEL_OK);
    assert(failed == 0);
    assert(parallel_for(pool, 100, 4, fail_range, NULL, &failed)
           == PARALLEL_OK);
    assert(failed == 1);
    assert(parallel_for(NULL, 10, 2, sum_range, slots, NULL)
           == PARALLEL_ERR_INVALID);
    assert(parallel_for(pool, 10, 2, NULL, slots, NULL)
           == PARALLEL_ERR_INVALID);
    parallel_pool_shutdown(pool, false);

    puts("test_parallel: OK");
    return 0;
}
