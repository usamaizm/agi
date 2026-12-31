# RSI proposal loop substrate

Status: implemented and unit-tested (`rsi_loop.c/.h`,
`tests/test_rsi_loop.c`, plus the executor `rsi_exec.c/.h`,
`tests/test_rsi_exec.c`, plus self-modification
`rsi_selfmod.c/.h`, `tests/test_rsi_selfmod.c`, plus candidate
build `rsi_build.c/.h`, `tests/test_rsi_build.c`); infrastructure
beside `node_bus`, not a registered stock module. Production
caller (Lane AI): one-shot `rsi status` / `rsi propose ...`,
in-process record-keeping only; self-modification has no
production caller yet. This is RSI-1 of
the recursive self-improvement game plan: the verified loop a
candidate change must pass through, as a record-keeping substrate,
with an executor that runs the sandbox checks and held-out
evaluation and feeds them through the loop.

## The loop

1. **Propose** — target and candidate digest, with the promotion bar
   pre-registered: minimum gain, maximum regressions, minimum
   held-out samples, whether sandbox pass is required. The bar is
   immutable; there is no API to change it, so a candidate cannot
   move its own goalposts.
2. **Sandbox verification record** — build/test/sanitizer results,
   bound to the exact candidate digest. A mismatched digest rejects
   untouched. A failing sandbox is recorded evidence and blocks
   evaluation when the bar requires sandbox pass.
3. **Held-out evaluation record** — baseline/candidate scores,
   held-out sample count, regressions, and counted abstentions,
   judged only against the pre-registered bar. Insufficient
   held-out samples or excess regressions fail regardless of gain.
4. **Promote or reject** — promotion only from evaluated-pass.
5. **Rollback** — only a promoted candidate, recorded.

Every transition appends one entry to an append-only consequence
ledger (monotonic sequence, handed out by copy, no mutation API).
A transition that cannot be recorded does not happen.

Proposals may parent other proposals up to a hard depth bound, so a
proposal about the proposal machinery itself goes through the same
loop with no exemptions — the recursion in recursive
self-improvement, at the record level.

## Executor

`rsi_exec_run` runs a candidate supplied as callbacks bound to the
proposal's exact digest: no callback runs on a digest mismatch, a
missing sandbox check counts as failed (never skipped), a required
sandbox failure rejects without running the evaluator, and the
held-out scorer counts candidate abstentions in the denominator
(score 0) and regressions per case before the loop judges the
recorded evaluation against the immutable bar. Callbacks never
receive the loop, so a candidate cannot mutate the record that
judges it. Auto-promote/auto-reject are caller flags; without them
the run stops at the evaluated stage.

## Self-modification execution (lane AR)

`rsi_selfmod.c/.h` (`tests/test_rsi_selfmod.c`) is the first slice
where promotion changes live state. A candidate is a sorted,
duplicate-free set of changes to named integer slots in a bounded
in-process self-image; its digest is computed from the canonical
encoding, never caller-asserted, so the evaluated candidate and
the applied candidate are the same bytes. Apply requires a
PROMOTED proposal with a matching digest, snapshots the image
first, and increments a generation counter. Rollback records the
loop rollback and restores the exact snapshot. One modification
may be active at a time. Protected slots (for example the
promotion bar or safety limits, as registered by the owner) can
never be changed by a candidate, including a recursive candidate
targeting this machinery itself.

Honest limits: this modifies bounded runtime parameters in
memory, not source code or the running binary. There is no
persistence and no production caller yet, so no stock parameter
is self-modified in the shipped binary today.

## Candidate source build

`rsi_build.c/.h` compiles one bounded candidate C source file
whose SHA-256 must match the expected digest before anything is
written or spawned (constant-time compare, fail-closed). The
compiler runs through `os_sandbox` (argv-only, no shell, process
group timeout, rlimits, capped output) with fixed flags; the
candidate program is never executed and the artifact is never
integrated into shipped code. The result is build evidence --
compiler exit, capped output, source and artifact digests -- for
the loop's sandbox record. Source/artifact paths are
digest-derived inside a caller workdir and created exclusively;
pre-existing paths refuse rather than overwrite.

Confinement caveat, explicit: `os_sandbox` is process/resource
isolation, not a filesystem or network jail. The compiler runs as
the same user and can reach whatever that user can. Compiling
untrusted source still trusts the toolchain and host account
boundary; namespace/seccomp/landlock confinement is a later slice
and is not claimed. No candidate-supplied flags, includes, or
libraries; single translation unit; no production caller yet.

## Honest limits

The executor's sandboxing is callback isolation and digest
binding; the candidate build adds an OS-sandboxed compiler
subprocess under the confinement caveat above. Still no code
integration on promote, and no code revert on rollback --
promotion records a decision, except that `rsi_selfmod` apply/
rollback changes and restores bounded in-memory runtime slots.
Knowledge promotion (PROPOSED to ACCEPTED) is not decided here and remains gated on the owner's
free-being ruling. Nothing here is autonomous self-modification
of shipped code yet; it is the auditable spine plus an in-process executor and
bounded runtime-slot self-modification that later phases (wiring
the merged OS sandbox as the runner, code integration/revert)
attach to; the OS sandbox (#276) is now called by the candidate
build slice, not yet by the executor's checks.
