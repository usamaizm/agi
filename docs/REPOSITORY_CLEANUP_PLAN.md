# Repository simplification plan

**Status:** active, staged cleanup. This is the canonical record of cleanup scope and gates; dated inventory belongs in [the consolidation audit](REPOSITORY_CONSOLIDATION_AUDIT.md).

## Goal

Reduce the cognitive and operational cost of understanding, building, testing, and changing this repository. Preserve useful research, working behavior, provenance, and independent alternatives. A smaller directory tree or module count is not itself success.

## Progress snapshot — 2026-12-29

- **Phase 0 — baseline:** initial tree, build, module-maturity, documentation, and open-work inventories recorded in [the consolidation audit](REPOSITORY_CONSOLIDATION_AUDIT.md). The dated 2026-12-09 inventory is explicitly historical; use its 2026-12-29 refresh for current counts.
- **Phase 1 — documentation/build friction:** in progress in [PR #305](https://github.com/usamaizm/agi/pull/305). Duplicate C standards are consolidated, `TODO.md` is now a tracker navigation page, historical module-pruning claims are labeled, eight abandoned placeholder paths and an unintegrated alias scaffold have been retired, and project status now reflects the generated maturity inventory.
- **Phase 2 — module ownership:** not started. The registry currently has 269 entries; maturity evidence classifies 18 narrow supported contracts, 18 placeholders, 1 optional integration, and 232 experimental modules. No registered module has been removed or merged.
- **Phase 3 — source layout:** not started. The canonical source manifest and registry-header discovery still require root-level files. Do not move files until all build and generator consumers are path-aware.
- **Code-level resource API hardening:** tracked separately in [PR #306](https://github.com/usamaizm/agi/pull/306); this is not a source-layout migration.

PRs are drafts. CI status must be checked against each exact head revision; no local test results are claimed.

## Immediate rules

1. Prefer extending an existing component over adding another module, registry, store, cache, abstraction, or lifecycle.
2. A proposed module must state its single responsibility, state owner, callers, tests, dependencies, maturity, and why an existing component cannot own the behavior.
3. Similar names do not prove duplicate behavior. Before merging or retiring code, trace symbols, runtime routes, state ownership, persistence, build membership, tests, and public compatibility.
4. No bulk source moves. Move one cohesive subsystem per reviewed change, updating generators, POSIX and Windows builds, includes, test rules, and docs together.
5. Change generated files only through their generators. Keep one authoritative input per generated inventory.
6. Do not delete experimental or placeholder modules merely to improve counts. Archive with provenance and a clear build/registration boundary when retirement is justified.
7. Avoid drive-by refactors. Each change needs one reviewable objective and a focused verification plan.
8. Keep main usable. Before editing, inspect open PRs for the same paths or behavior. Extend or supersede existing work instead of opening a duplicate. Draft PRs are not evidence of integration; resolve overlapping work before layering more changes on top.

## Proposed target layout (not yet migrated)

Keep policy, build entry points, and contributor entry points at the root. Group maintained implementation by stable subsystem boundaries under src/, not by vague synonyms or one directory per tiny module:

- src/core/: process entry, lifecycle, allocation, error/status, shared contracts.
- src/runtime/: kernel, ports, routing, scheduler, reactor, event transport.
- src/knowledge/: canonical assertions, graph, provenance, retrieval, persistence.
- src/cognition/: reasoning, inference, world models, attention, metacognition.
- src/learning/: learning, evaluation, consolidation, rollback.
- src/interfaces/: CLI, language adapters, sensors, hardware and external providers.
- src/experimental/: code intentionally outside the supported runtime contract.

This is a boundary hypothesis, not a mandate. Leave a subsystem at the root until ownership and dependencies are understood. Tests stay under tests/, generators and canonical manifests under build_support/, maintained docs under docs/, and experiments/archives retain provenance. Avoid nesting solely for appearance.

## Work sequence

### Phase 0 — trustworthy baseline
Refresh tree, source, test, module, documentation, CI, issue, and PR inventory. Identify stale facts, duplicate policies, generated-file ownership, placeholder paths, and overlapping work. State what was inspected; an inventory is not a line-by-line code audit.

### Phase 1 — documentation and build friction
Maintain one C engineering standard and one owner per fact. Remove stale counts and launch instructions; point to canonical build/test inventory. Remove accidental duplicate Make targets and dependency declarations. Consider consolidating repeated test compiler recipes only after each target's actual C inputs, header dependencies, compile flags, and link libraries are mapped and verified. Split or generate build metadata only when it reduces total complexity and remains debuggable.

### Phase 2 — module ownership
Reconcile registry with source manifest, real routes, callers, tests, and maturity. Identify true duplicate responsibilities, not similar names. Decide which components become helpers, remain independent, or are archived. Keep compatibility aliases explicit; no bulk merge/delete.

### Phase 3 — source layout
First make source discovery, registry generation, runtime-boundary checks, Make, MSVC, and CI consume a path-aware canonical manifest. Ensure boundary checks cover only explicit application roots (not tests or archives). Preserve relative paths in MSVC object names (the current planner flattens basenames) and include nested headers in dependency snapshots (the current planner tracks root headers only). Move one cohesive subsystem at a time, preserving history where possible. Require POSIX build/test, Windows build, generator freshness, and Markdown-link checks per migration.

### Phase 4 — implementation boundaries
Consolidate duplicate state ownership, persistence, registries, and APIs only where call-graph and behavior evidence support it. Prefer small cohesive APIs and explicit ownership over new orchestration layers. Add preservation tests before removing legacy paths; measure before optimizing.

### Phase 5 — verified retirement
Inspect history, references, build inputs, docs links, and external expectations. Remove only paths proven unused or superseded. Preserve useful research in a clearly labeled archive.

## Completion gates

A tranche is complete only when scope is narrow; contracts remain unchanged unless intended; source/generated inventories agree; focused tests and CI pass on the exact revision; POSIX and Windows effects are accounted for; docs and links are updated; and risks and remaining work are recorded.

## Stop conditions

Split work if it requires guessing module ownership, changes multiple persistence formats, breaks compatibility without migration, hand-edits generated files, or mixes behavior redesign with file movement. Human review is required for module retirement, public API removal, state-store consolidation, and irreversible data migrations.

## Limits

This cleanup does not establish AGI capability or imply all 269 registered names are complete implementations. The goal is a comprehensible, testable research codebase with honest boundaries.
