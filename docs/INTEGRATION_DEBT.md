# Integration debt — measured audit and ranked wiring queue

Measured 2026-12-29 against main `b2fc198` (#283). This page is the
canonical list of substrates that are compiled and tested but not
reached by any production path, duplicate stores that must converge,
and the report-sync handler pattern that inflates apparent wiring.
It is a queue, not a capability claim: nothing below is integrated
until its slice lands with a production caller and a test that
exercises that caller.

## Method

A root `.c` file counts as caller-less when none of its exported
function names appear in any other root `.c` file (token scan;
tests excluded). Strings/comments can only hide debt, never invent
it, so the list is a floor. Handler depth is from the handler audit
(15 operational / 236 state-validate-only / 18 placeholder of 269).

## Caller-less substrates (compiled, tested, unreachable)

| Substrate | What it does | Safe wiring slice |
|---|---|---|
| `module_alias.c` | 17 alias → canonical mappings, receive-only descriptors | **Wired in this slice** (below) |
| `dynload.c` | Runtime shared-library node loading, ABI v1 | CLI load/unload through the agency gateway permission path; loading executes code with full privileges, so this is gated, never automatic |
| `os_sandbox.c` | POSIX subprocess isolation (argv-only, rlimits, group kill) | RSI candidate build/test caller; process/resource isolation only, not a filesystem/network jail |
| `rsi_selfmod.c` | Bounded in-memory self-modification slots | RSI closed-loop caller after sandbox + held-out eval; no shipped-code modification yet |
| `rsi_exec.c` | Digest-bound RSI evaluation executor | Same closed-loop caller as above |
| `auto_rollback.c` | Regression-signal rollback policy, digest-verified snapshots only | Production signal feed from completed experiments; experiments themselves need a caller first |
| `spatial_map.c` | 3D grid (Morton, log-odds, unknown ≠ free) + barycentric layer | Perception caller once a real spatial input exists; a synthetic CLI check would be machinery theatre |
| `diagnostics.c` | Bounded diagnostic event ring (128 records) | Record startup/shutdown/state-load failures in `main.c`; surface count in `doctor` only once records can persist or be read in-process |
| `health_monitor.c` | Component heartbeat/stale evaluation | Harness heartbeat for declared routes; evaluate in `doctor`/status from measured route readiness, never self-reported health |
| `adapter_registry.c` | Adapter enable/invoke registry | Wire only when a real adapter (desktop/browser) exists to register |
| `artifact_integrity.c` | Artifact registration/integrity records | RSI candidate artifact caller alongside the sandbox build |
| `decision_engine.c` | Candidate/criterion scoring | Planning/action-selection caller with counted abstention |
| `ethernet_udp.c` | UDP transport provider | Interconnect caller after discovery/auth ruling; loopback test needs CI |
| `hypothesis_engine.c` | Hypothesis/evidence store | Reasoning caller; must not bypass PROPOSED-only entry |
| `learning_evaluator.c` | Learning decision evaluator | Milestone D caller; promotion remains owner-gated (free-being ruling) |
| `runtime_orchestrator.c` | Runtime service registration | Harness service table, or retire in favour of `node_bus` discovery |
| `reflexes.c` | Canned pattern → response table | Justify-or-retire: canned replies conflict with truth-first answering; do not wire as-is |
| `module_server.c` | `register_all_modules` | Justify-or-retire against `module_registry.c`/`harness.c` registration paths |

## Duplicate stores that must converge

- **Goals, three representations:** cognition-internal goals/plans
  (live), `goal.c`, and `planning.c` stores. `goal_record.c` +
  `agi goals` report the canonical merged view read-only; no store
  is migrated or retired yet. Convergence slice: write through the
  canonical record, then retire readers one at a time.
- **Knowledge, layered stores:** flat `knowledge.c` facts (teach
  path), canonical `knowledge_graph.c` assertions (PROPOSED-only),
  `knowledge_base.c` self/world model, `semantic_memory.c`
  relations. Teach mirrors into assertions; the flat store is still
  what `know` prints. Convergence slice: `know` reads assertions
  with status shown, flat store becomes a cache or retires.
- **Memory family:** `memory.c` (STM/LTM items), `working_memory.c`,
  `episodic_memory.c`, `long_term_memory.c`, `short_term_memory.c`,
  `semantic_memory.c`. Distinct roles, overlapping persistence.
  Convergence slice: one persistence discipline (atomic save,
  digest, fail-closed load) across all of them before any merge.
- **Experiment records:** `experiments.c` (snapshot/rollback) vs
  `research_modules.c` experiment state. One should become the
  record; the other a view.

## Report-sync handlers

181 headers declare a `*ReportMsg` payload: the handler validates
and records producer-reported state, then reports it back. That is
honest fail-closed behaviour, but it is not integration — no
command is executed, no reply correlates, and only 13 declared
production routes exist in `harness.c`. Deepening order: kernel
command/query, mind modules, sensors, body/memory, agency/planning
(handler tranches), each converting report-sync to typed
request/response with a production caller. A handler counts as
integrated only when a route or caller sends it real work and a
test observes the exchange.

## This slice: module_alias gets a production caller

The alias layer existed to make duplicate-name complexity legible,
but nothing called it, so the legibility never reached a user or a
contributing agent. Now:

- `agi modules list` annotates alias modules inline
  (`containers (alias of container)`).
- `agi modules show <name>` resolves one name fail-closed: alias →
  canonical, canonical → its aliases, compiled module without a
  mapping, or unknown (exit 1). Read-only; deletes nothing, folds
  no state, changes no stock wiring.
- `agi doctor` validates the alias table invariants and fails if
  the table is unsound.

`error`/`errors` remain unaliased, per owner direction. Retiring an
alias's stock registration is a later, separately ruled slice.

## Rules for closing debt

1. A substrate is integrated only with a production caller plus a
   test through that caller; a new test of the substrate alone
   changes nothing.
2. No synthetic caller to make the table shorter (no fake spatial
   input, no self-reported health, no canned reflex replies).
3. Gated substrates stay gated: dynload through the agency
   permission path, promotion machinery under the free-being
   ruling, deletions under the keystone ruling.
4. When a slice lands, delete its row here in the same change.
