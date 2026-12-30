# Local benchmarks

Reproducible wall-clock timings of named local workloads, so a
contributor can measure the effect of a change on this machine
instead of guessing. Run:

```sh
make bench            # or: sh benchmarks/run_local_bench.sh [iterations]
JOBS=8 STATUS_RUNS=50 sh benchmarks/run_local_bench.sh 5000
```

## Workloads

- **clean_build** — one `make clean` + `make -j$JOBS` (default 4),
  including the source-manifest and self-containment checks.
  Single sample; build caches and machine load dominate variance,
  so repeat before drawing conclusions.
- **agi_status_process** — full `./agi status` process invocations
  (startup + render + exit), median/min/mean/max over
  `STATUS_RUNS` runs (default 20).
- **reasoning_chain_8hop_fixture** — in-process
  `reasoning_consult_chain` over a synthetic 8-hop `is_a` fixture
  (`n0 -> ... -> n8`), fresh `ReasoningState` per iteration
  (initialization is part of the measured cost). The fixture
  assertions are inserted directly as ACCEPTED, the same fixture
  style as `tests/test_reasoning_query.c`; production knowledge
  entry is PROPOSED-only and the benchmark promotes nothing.
- **rsi_record_cycle** — one full proposal-loop record cycle on a
  fresh loop: propose with a pre-registered bar, record sandbox,
  record held-out evaluation, promote, roll back. This is the
  record-keeping substrate; it executes and integrates nothing.

In-process workloads run `iterations` timed samples (default 2000)
after `iterations/10 + 1` untimed warmup calls, each iteration
timed individually so median/min/max are real per-iteration
samples, not a bulk average. Every workload returns a checksum
folded into a printed `sink`, so measured work cannot be
optimized away and a silently failing workload is visible
(the runner exits nonzero if a sink is zero).

## Methodology and honest limits

- Every number is a wall-clock timing on one machine at one
  moment. The runner prints an environment record (OS/kernel/arch,
  compiler version, jobs, iteration counts, git head when
  available) alongside the results; numbers without that record
  are not interpretable.
- These timings measure how long the named code paths take. They
  are **not** capability scores, intelligence measures,
  generalization evidence, or cross-machine comparisons, and no
  such claim should be made from them.
- Synthetic fixtures measure the fixture path, not production
  data shapes. Real workloads (larger knowledge stores, contended
  state, cold caches) will differ.
- The build step deletes build artifacts via `make clean`; it
  never touches sources or state files outside `build/`.
- For evaluation of behavior (as opposed to speed), see
  [EVALUATION_PLAN.md](EVALUATION_PLAN.md) and
  `benchmarks/run_suite.py`; this page is only about local timing.

## Files

- `benchmarks/bench_harness.h/.c` — monotonic clock, per-iteration
  runner, min/median/mean/max statistics (fail-closed inputs).
- `benchmarks/bench_main.c` — the in-process workloads.
- `benchmarks/run_local_bench.sh` — environment record, build and
  status timing, then the in-process runner.
- `tests/test_bench_harness.c` — focused tests for the statistics
  and runner contract.
