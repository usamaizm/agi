# Documentation audit history

## Historical audit — 2026-12-07

- Added this directory's navigation index so contributors can find the canonical
  page for runtime behavior, persistence, build/test instructions, research, and
  design proposals.
- Added a build and testing guide checked against the current Makefile and
  GitHub Actions workflow. At that time it listed 18 dedicated test binaries plus the
  scripted smoke test and described the Windows job's build-only scope.
  The current guide now treats the Makefile as the canonical test inventory.
- Replaced the system map's stale execution narrative with a shorter
  source-of-truth map. Detailed message and persistence tables now have one
  canonical home rather than being copied into several overview documents.
- Corrected stale heartbeat claims in the protocol, project-assessment, and
  nervous-system overview text. The current reactor waits for mailbox activity
  or explicit timer deadlines; the running code does not create a periodic
  heartbeat or module sweep. Heartbeat-driven housekeeping remains a design
  idea in the nervous-system proposal, not current behavior.
- Linked the documentation index and build guide from the README's navigation.

## Duplication policy

The repository contains documents with intentionally different purposes:
public overview (README), intended architecture (ARCHITECTURE), current source
navigation (SYSTEM_MAP), generated module inventory (MODULES), and evidence
review (EVALUATION / PROJECT_ASSESSMENT). Collaboration registers (CHAT,
DISCUSSION, SUGGESTIONS) also serve different workflows. These should not be
collapsed merely because they repeat project vocabulary.

To prevent accidental duplication:
- Keep current runtime facts in SYSTEM_MAP, PROTOCOLS, PERSISTENCE, and
  BUILD_AND_TESTING.
- Keep design intent in ARCHITECTURE, NERVOUS_SYSTEM, and COGNITION_UPGRADE.
- Keep per-module inventory only in generated MODULES.md.
- Keep current task status in GitHub issues/PRs; TODO.md is a convenience
  mirror, not an independent task database.
- Link to canonical material rather than copying large tables.

## Code-commenting work in this branch

- Added declaration-level contract comments to `port.h`, `kernel.h`, `timer.h`, `reactor.h`, `scheduler.h`, `router.h`, `knowledge_graph.h`, and `model_provider.h`.
- Corrected the stale per-tick wording in `router.c` and the router header. The router consumes at most one pending signal per `router_run()` invocation; it does not require a tick.
- Added `docs/CODE_DOCUMENTATION_STANDARD.md` with explicit expectations for file headers, public API contracts, ownership, invariants, generated files, and review.

## Follow-up items

This branch is a focused documentation repair, not a claim that every source
file has been individually documented. The repository contains hundreds of C
and header files; file-level API comments and module-specific behavior still
need a systematic pass against each implementation. The generated module
index should remain generated, and its generator should be the authority for
inventory facts.

A full link check, Markdown lint, and build/test run must be executed in a
checkout of this branch before merge. The GitHub file-editing connection used
for this pass does not provide a local checkout in which to run those tools.
Do not mark those checks as passed until they are run.


## Documentation refresh — 2026-12-09

This pass follows the unified launch lifecycle merged in PR #110 and aligns
public-facing documentation with the implementation on `main`.

- Refreshed the README navigation and added an explicit interface-status
  summary: terminal is implemented; desktop and browser interfaces remain
  planned.
- Clarified that all current launch modes share one application lifecycle,
  while reactor is a runtime mode and autonomous is a demonstration path.
- Updated the evaluation baseline to avoid stale module/test inventory counts
  and revision-specific compiler warning totals. Generated inventories and
  the Makefile remain the sources of truth for those facts.
- Kept the current launch contract and retired-switch behavior in
  `docs/ENTRYPOINT_ARCHITECTURE.md`, `SYSTEM_MAP.md`, and
  `docs/BUILD_AND_TESTING.md`; the README links to those canonical references.
- Updated the roadmap with the completed unified-launch milestone.

This is a focused documentation consistency pass, not a claim that every
research note, historical assessment, source comment, or module description
has been re-audited. Historical audit findings remain dated snapshots.
Repository-local Markdown links and the full build/test suite must be checked
in CI before merge; no local checkout was available during this pass.

## Documentation sweep — 2026-12-29 (main `b2fc198`, #283; refreshed onto `749ea94`, #310)

All 85 Markdown files were audited for stale claims against the tree.
Canonical current-behavior pages were corrected in place: ARCHITECTURE,
ROADMAP, SYSTEM_MAP, EVALUATION, SELF_IMPROVEMENT, STATE_LIFECYCLE,
docs/PERSISTENCE, docs/BUILD_AND_TESTING, docs/ENTRYPOINT_ARCHITECTURE,
docs/AGENT_GUIDE, and docs/CONCEPTS (one-shot CLI after REPL removal
#248; 269/269 fail-closed handlers #245 with most state/validate-only;
RSI substrate/executor/sandbox/self-modification #260/#270/#276/#277;
ten persistence stores with correct bit order; durable atomic saves
#278; Windows CI test scope; 135 unique TEST_BINS entries at the refresh base).

Historical/snapshot documents received or refreshed superseded banners
instead of silent rewrites: docs/NERVOUS_SYSTEM (design + dated log),
docs/PROJECT_ASSESSMENT, docs/SELF_CONTAINMENT_AUDIT,
docs/AGI_CAPABILITY_MATRIX, docs/RELEASE_0_1, docs/COGNITION_UPGRADE,
docs/REPOSITORY_CONSOLIDATION_AUDIT, and SUGGESTIONS. ASSESSMENT.md and
AGI_FIX_SUGGESTIONS.md already carried adequate historical banners.

Known mismatch recorded, not papered over: the Makefile `clean` target
deletes persisted state files and no `clean-state` target exists, while
older README/PERSISTENCE text claimed the opposite. Documentation now
warns truthfully; splitting state deletion into its own target is the
recommended Makefile fix.

Front-door README/TODO/MILESTONE_STATUS/CONTRIBUTING staleness is handled
by a separate staged set; this sweep deliberately avoided duplicating it
except for the `make clean` warning above.
