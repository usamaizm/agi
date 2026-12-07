# Repository review

**Review date:** 2026-12-06  
**Review branch:** `overhaul/repository-review`  
**Baseline:** `upgrade/async-event-runtime` at `86aabbef7426e7a5b04112f39ad525e1c7c30a24`  
**Status:** active review; findings below are not a claim that every experimental source file has received a line-by-line audit.

## Scope and method

This pass inspected the repository tree and build manifests, the generated module registry, the supported startup/runtime paths, port transport, scheduler/reactor integration, cognition entry points, memory and knowledge-graph implementations, diagnostic/reward modules, test targets, and the existing project assessments. The repository's own `AGENTS.md`, `SYSTEM_MAP.md`, `EVALUATION.md`, and `docs/PROJECT_ASSESSMENT.md` contain a prior module-by-module review; those findings are treated as prior evidence and are not silently presented as a new line-by-line verification.

The current tree contains 318 root-level C files and 321 headers. The default Make and Windows builds compile the complete C-source manifest. The existing tests behaviorally exercise only a small subset of that collection; most experimental files are compile-checked rather than behaviorally validated.

## Findings

### Critical reliability and correctness

| Finding | Evidence | Disposition in this branch |
|---|---|---|
| Partial port-manager initialization could leave missing synchronization objects while startup continued. The initializer returned no status and the kernel checked only the global wait handle. | `port.c`, `port.h`, `kernel.c` | **Fixed:** initialization now returns a status, rolls back every successfully allocated handle on failure, and the kernel aborts startup if initialization fails. Call sites and regression assertions were updated. |
| The interactive `-a` entry point returned before common persistence and module cleanup. | `main.c`, `agi.c` | **Fixed:** all modes now return through the same shutdown/save/cleanup path. |
| The `-i`, `-a`, and `think` paths maintained separate `Cognition` objects. A normal input was perceived explicitly and then perceived again by `cognition_cycle`. | `main.c`, `agi.c`, `think.c`, `cognition.c` | **Partially fixed:** the entry points now share the registered cognition singleton and `cognition_cycle` no longer replays stale input. The separate `AGICore` state used by legacy beliefs/drives commands remains to be reconciled. |
| Diagnostic and audit modules injected random counter changes and reward actions; vitals inferred CPU load, memory use, and temperature from unrelated values or random numbers. The graph module also seeded placeholder knowledge and randomly inserted graph facts/rewards. | `telemetry.c`, `audit.c`, `vitals.c`, `knowledge_graph.c` | **Neutralized:** instrumentation is passive, unavailable vitals are represented as unknown (`NAN`), and graph changes require explicit API calls. Regression tests now cover passive audit/telemetry behavior, counter overflow, and invalid names. |

### High-priority architecture and evidence gaps

1. **Experimental code is still in the production build.** The default source manifest compiles all 318 root-level C files and the registry exposes a very large module catalogue. The prior repository assessment records 284 of 286 modules using the shared `dummy_handler`. Registration and compilation are not evidence of working capability.
2. **Behavioral coverage is narrow.** Before this branch, the configured suite had 17 test binaries and a smoke test; the binaries link only a small fraction of the root source collection. This branch adds an instrumentation regression binary. The remaining experimental modules are not behaviorally verified by a green core suite.
3. **The event runtime is not yet asynchronous in execution.** The event-driven kernel still scans registered mailboxes when the global wait handle wakes and invokes callbacks serially on the reactor thread. Adaptive priority affects real dispatch order, but there is no bounded worker pool, per-module execution serialization across workers, futures, cancellation propagation, deadline enforcement, or worker lifecycle supervision.
4. **The scheduler exists twice.** The kernel owns a private `SchedulerState`, while the registered scheduler module exposes a separate static state and no-op run callback. The public module should not imply it is the service instance used by the kernel.
5. **Safety policy is scaffolding, not an enforcement boundary.** `safety_check` and `safety_enforce_cognition` have no production callers in the reviewed baseline. The `-a` UI now labels the displayed settings as not enforced; actual side-effect gates remain unimplemented.
6. **Prediction “accuracy” is not empirically evaluated.** The displayed value is an internal heuristic, not a score computed against held-out or observed outcomes. The interactive UIs now label it as an unevaluated heuristic. A proper evaluation protocol and outcome-linked records are still required.
7. **Knowledge-graph integration is incomplete.** The triple API has component tests, but persistence and a production query path are not wired into the interactive application. Loading currently appends to process-global state, so repeated loads can duplicate triples.
8. **Persistence is inconsistent.** The memory store writes directly to its destination rather than using an atomic replacement strategy; a failed save can leave a truncated file. Store-load errors in startup are discarded in the current application path.
9. **Lifecycle safety is not ready for worker concurrency.** Module unregister is explicitly restricted to a quiescent reactor. Any worker implementation must add ownership, in-flight accounting, cancellation/join, and shutdown ordering before unregister or state destruction can be safe.
10. **The documentation is partly stale.** Some system-map and assessment passages still describe the former heartbeat/tick behavior, old cognition duplication, and old test counts. Those references need to be reconciled with the event-runtime branch and the fixes here.

### Cleanup candidates

The root is a flat catalogue of 318 C files and 321 headers; 241 C/header files are under 1 KB. The prior inventory also records 50 singular/plural filename pairs and explicitly named placeholder/legacy files such as `x_*`, `unused.*`, and `deprecated.*`. Small size or a suspicious name is not sufficient proof of dead code. Before deletion, each candidate needs reference analysis, build-manifest analysis, and an explicit decision to either remove it or preserve it under an experimental boundary.

## Changes made in this branch so far

- Made port-manager initialization fail atomically and updated its callers.
- Removed duplicate cognition instances from the `-a` and `think` paths; removed implicit stale-input perception from `cognition_cycle`.
- Routed `-a` through the common save/cleanup path.
- Removed random reward/counter activity from audit and telemetry, synthetic values from vitals, and random placeholder mutation from the knowledge-graph module.
- Made unavailable vitals explicit and made telemetry/audit input bounds and integer overflow checks explicit.
- Added a regression test for passive instrumentation and invalid/overflow inputs.
- Changed user-facing labels so heuristic scores and safety scaffolding are not presented as measured accuracy or enforced controls.

These changes are awaiting CI verification. They are not described as passing until the relevant workflow completes.

## Recommended sequence

1. **Make the production boundary real:** reduce the default registry/build to a small supported core; preserve experiments in a clearly separate build or directory and remove dead/dummy modules from the runtime.
2. **Finish cognition consolidation:** decide whether `AGICore` is a distinct bounded subsystem or obsolete duplicate state; persist the single supported cognition state; remove self-reported “accuracy” semantics.
3. **Replace mailbox sweeps with explicit ready-event delivery:** make queue readiness observable without scanning every registered module.
4. **Implement bounded asynchronous execution:** one active callback per module, bounded global queue, explicit backpressure, request/response futures, deadlines, cancellation, fault reporting, graceful shutdown, and join semantics. Do not add concurrency before state ownership and lifecycle rules exist.
5. **Unify the scheduler service:** one owned instance with a documented interface, starvation/fairness tests, and measured feedback.
6. **Make contracts and safety real:** typed/versioned messages, declared capabilities/permissions, and mandatory gates around filesystem, network, code-generation, and self-modification side effects.
7. **Close persistence gaps:** atomic writes, checked startup loads, versioned formats, idempotent graph loading, and tests for corruption/recovery.
8. **Expand behavioral verification:** each supported module gets contract, malformed-input, failure, resource-bound, and platform tests. Keep experimental code explicitly unverified.
9. **Remove confirmed dead code and stale documentation:** use call/reference evidence and update generated registries/manifests in the same change.

## Verification policy

A successful build proves compilation only. A passing test proves only the behavior asserted by that test. CI status, exact commands, and unverified areas must be reported against the exact commit under review. No merge is authorized by this review document.
