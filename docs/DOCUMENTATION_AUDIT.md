# Documentation audit — 2026-12-07

## Changes in this branch

- Added this directory's navigation index so contributors can find the canonical
  page for runtime behavior, persistence, build/test instructions, research, and
  design proposals.
- Added a build and testing guide checked against the current Makefile and
  GitHub Actions workflow. It lists all 18 dedicated test binaries plus the
  scripted smoke test and describes the Windows job's build-only scope.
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
