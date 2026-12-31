# RSI closed loop

`rsi_closed_loop.c/.h` wires the four merged RSI pieces into one
bounded cycle. Base: main `b2fc198`.

## Cycle

1. **Propose** — `rsi_selfmod_propose` validates the slot change
   set (known, unprotected, actually different), computes the
   candidate digest itself, and opens an `rsi_loop` proposal with
   the promotion bar pre-registered and immutable.
2. **Sandbox** — `rsi_exec_run` runs build/test/sanitizer checks
   that are real `os_sandbox` subprocess runs: argv-only, absolute
   `argv[0]`, rlimits, timeout group-kill, capped output. A
   missing command is a failed check, never a skipped one. When
   the bar requires sandbox pass, a failing sandbox rejects the
   proposal without running the evaluator.
3. **Held-out evaluation** — baseline and candidate scored per
   case; candidate abstentions score 0 and stay in the
   denominator; regressions are cases where candidate < baseline.
   Judged only against the pre-registered bar.
4. **Promote + apply** — only an evaluated-pass proposal is
   promoted, then `rsi_selfmod_apply` snapshots the self-image
   and applies the bounded slot change.
5. **Post-apply regression probe** — the held-out cases (or a
   caller-supplied regression set) are re-scored with the same
   counting. Regressions beyond the bar, gain below the bar, or a
   non-finite score roll back exactly: `rsi_selfmod_rollback`
   restores the snapshot verbatim and records the loop rollback.

`rsi_closed_rollback` exposes the same exact rollback explicitly
for a kept modification. One active modification at a time.

## Fail-closed

Invalid request, missing sandbox command when required,
unavailable OS sandbox (Windows), protected/unknown slot, digest
mismatch, and non-finite scores refuse or reject without applying
anything. Return values: `1` promoted/applied/kept, `0` cycle
completed with nothing kept, `-1` invalid/fail-closed.

## Honest limits

- The applied change is a bounded in-memory slot (runtime knob),
  **not shipped source/binary self-modification**, and there is
  no persistence.
- Sandbox commands are caller-supplied; this caller does not
  build candidate source itself. `os_sandbox` is process/resource
  isolation, not a filesystem/network jail.
- Knowledge promotion (PROPOSED → ACCEPTED) is not decided here.
- CLI caller: `agi rsi cycle` (see RSI_CYCLE_CLI.md); infrastructure beside `rsi_loop`,
  not a registered stock module.
