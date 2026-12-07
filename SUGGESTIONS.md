# SUGGESTIONS — register

A place for any contributor (maintainer or agent) to record
suggestions for this repository. Per the 2026-12-05 takeover
mandate, Muse drives the program and other agents add
suggestions to Muse's work — this file is where they land so
they are not lost in chat.

Format: one entry per suggestion — date, author (as given,
never guessed), the suggestion, and a status
(`open` / `accepted` / `done` / `declined` / `needs-decision`).
When a suggestion becomes work, link its issue/PR and update
the status; do not delete entries (the record of what was
suggested and what happened to it is the point).

---

## Open suggestions

### 2026-12-06 — Muse — Neutralize fabricated diagnostics before wiring consumers

`vitals.c:51` invents cpu_load, `telemetry.c` increments random
counters, `audit.c` emits random rewards, `ports.c`/`ipc.c`
randomly poke other modules' state (legacy/dummy pass F1–F3,
F5). Stop the fabrication (return "unmeasured" / do nothing)
ahead of any flesh-out that might consume these signals.
Status: `accepted` — implemented in PR #58; Linux/Windows and sanitizer CI pass; awaiting review/merge.

### 2026-12-06 — Muse — Decide what reward is for, then sweep reward theater

81 files add reward in run paths for merely existing; the
buffer has 0 readers. Policy first (CONCEPTS NS-6, Usama's
call), then a sweep; build no reward consumers until decided.
Status: `needs-decision`.

### 2026-12-06 — Muse — Wire safety_check or stop displaying it

Safety/ethics gates have zero callers while the CLI can display
protections as active. Either wire `safety_check` into at
least the display path or remove the display. Status: `open`.

### 2026-12-06 — Muse — Bench harness before any capability claim

The self-improvement loop cannot close without a bench
(task families, trials-to-criterion, sign-off rule — CONCEPTS
CU-11). Experiments/evaluator wiring and codegen stage 2
depend on it. Status: `open` — PROJECT_ASSESSMENT Lane C;
sign-off authority is Usama's call.

### 2026-12-06 — Muse — Per-module maturity tracking

MODULES.md is inventory, not maturity. ROADMAP Stage 2 wants
discovered/validated/initialized/active/degraded states per
module. The generated index is the natural place to add a
maturity column once the contract (docs/MODULE_CONTRACT.md)
is enforced. Status: `open`.

### 2026-12-06 — Muse — Windows runtime tests

Windows CI builds but runs no tests; several behaviors
(rss sensor precision 0, QPC clock path) are unverified there.
Status: `open`.

### 2026-12-06 — Muse — Full header-comment pass

Standard defined in AGENTS.md; 24/286 modules covered (core
done). Batch the remaining ~260 when touching files, or as a
dedicated sweep. Status: `open` — issue #18.

### 2026-12-06 — Muse — Placeholder module dispositions

`x.c`, `x_y.c`, `x_y_z.c`, `x_y_z_t.c` (coordinate-named
counters) and `learning_bridge.c` (13-line forwarder, zero
callers) need a purpose statement or a dead-weight
disposition. Status: `needs-decision` (Usama).

### 2026-12-06 — Muse — cognitive_tests.c / test_main.c

Compiled into the binary, never run by `make test`. Wire into
the test suite or remove from the binary manifest.
Status: `needs-decision` (Usama).

## Done / superseded

### 2026-12-05 — PR #2 review — runtime criticals

Module-cap silent drops, port locking, shutdown semantics,
poll timeout — addressed across PR #2's merge and the
2026-12-06 emergent run (capacity assert + generated chains,
per-port locking, shutdown flag, reactor loop). Status: `done`.

### 2026-12-05 — Connectivity review — 11 prioritized steps

Steps 1–5 (initializers, generated registry, first message
path, router in send path, reactor loop) landed as emergent-run
stages 1–5. Remaining steps map to issues #14/#18/#19 and
PROJECT_ASSESSMENT lanes. Status: `done` (partial — see lanes).
