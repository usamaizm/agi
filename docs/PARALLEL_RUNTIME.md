# Parallelization runtime

Lane BI. `parallel.c` / `parallel.h`: a bounded work queue with a
worker pool, infrastructure beside `node_bus`, not a registered
module. **No production caller yet** — this slice is the runtime
substrate other lanes (collaboration, parallel implementation,
evaluation sweeps) can submit work to.

## Contract

- `parallel_pool_create(workers, capacity, &pool)` — workers
  1..64, queued capacity 1..65536. Partial thread-start failure
  stops and joins the workers that did start and frees everything:
  no half-alive pool.
- `parallel_submit(pool, fn, arg, &id)` — FIFO, monotonically
  increasing ids from 1. Every accepted item runs **exactly
  once**. A full queue rejects with `PARALLEL_ERR_FULL`
  (backpressure) instead of growing or dropping silently;
  submission after shutdown rejects with `PARALLEL_ERR_CLOSED`.
  Rejections are counted.
- Callbacks return 0/nonzero; completions and failures are counted
  separately. Once idle, the accounting invariant holds:
  `submitted == completed + failed + cancelled`.
- `parallel_wait_idle` blocks until the queue is empty and
  nothing is running.
- `parallel_pool_shutdown(pool, cancel_queued)` — running items
  always finish; queued items either drain (run) or are cancelled
  and counted. Nothing disappears uncounted.
- `parallel_for(pool, n, chunks, fn, arg, &failed)` —
  deterministic parallel map: `[0, n)` split into at most
  `chunks` contiguous, disjoint, exact ranges (0 = one per
  worker), each range's failure reported. Coverage does not
  depend on completion order.

## Rules for callers

- Callbacks run on worker threads and must be thread-safe with
  respect to their own arguments.
- A callback must not submit to, wait on, or shut down its own
  pool (deadlock / stranded work). Nested parallelism uses a
  separate pool — the test suite demonstrates shutdown-from-
  another-pool.
- Argument lifetime is the caller's responsibility until the item
  completes (or is counted cancelled at shutdown).

## Portability

POSIX pthreads and Win32 threads (`CRITICAL_SECTION` /
`CONDITION_VARIABLE` / `CreateThread`) behind a small internal
shim, following the `port.c` precedent. `-pthread` is already in
`LDLIBS`.

## Honest limits

- No priorities, work stealing, affinity, or deadlines; FIFO only.
- No production caller yet: cognition, bus dispatch, and
  evaluation still run on their existing paths. Wiring a caller
  is a later slice and must preserve each caller's ordering and
  fail-closed semantics.
- `parallel_for` waits for pool idle, so it also waits for
  unrelated queued work on the same pool.

## Verification

`tests/test_parallel.c`: invalid configs, exactly-once under
contention (200 items, 4 workers), monotonic ids, failure
counting, accounting invariant, deterministic backpressure
(gated worker, capacity 2), deterministic cancel shutdown via a
helper pool (cancelled counted before gate release, closed
rejection, cancelled items never run), drain shutdown, and
`parallel_for` exact coverage including uneven splits,
per-worker chunks, chunk clamping, `n == 0`, and failed-range
reporting.
