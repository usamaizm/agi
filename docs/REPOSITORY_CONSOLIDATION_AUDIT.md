# Repository consolidation audit

**Audit baseline:** `main` at `d24f26abfb32623cce292dc45774c8352ce1f644` (2026-12-09)  
**Status:** Phase 0 standards and migration plan; source relocation has not begun.

> **Historical baseline notice:** the initial inventory and findings below describe the repository at `d24f26a` on 2026-12-09. They are retained as historical evidence, not current instructions or counts. The 2026-12-29 refresh, verified removals, and current counts appear in [Current inventory refresh](#current-inventory-refresh--2026-12-29). In particular, the placeholder paths listed in the historical findings were subsequently inspected and removed in cleanup PR #305.

This document records the initial repository-wide inventory, defines preservation guarantees, and sets engineering gates for a safe, incremental reorganization. The maintainer has authorized future relocation of modules into appropriate folders, but has explicitly prohibited deleting modules at this stage. This PR itself remains a planning and standards change: it does not move source files, remove modules, or change runtime behavior.

## Executive conclusion

AGI needs better organization and a more reliable documentation system, but it does not need to become a smaller or more rigid project. The repository's open-ended research character is intentional. Consolidation should reduce duplication, stale guidance, and navigation cost while preserving independent experiments, incomplete modules, alternative theories, and the ability to replace today's architecture.

The highest-risk mistake would be to treat this as a bulk directory cleanup. The active build and registry tooling currently assume a root-level C source/header layout. A source move is therefore a build-system migration and must be designed, tested, and landed incrementally. The goal is clearer ownership and discoverability while preserving every module, including experimental and placeholder work—not reducing the module count.

## Audit scope and evidence

The initial pass inspected the complete Git tree, root and nested directory inventories, the main documentation map, key architecture/build/persistence/evaluation documents, generated module inventories, build manifests and generators, the current CI run, and all currently open issues and pull requests.

This pass is an organizational and documentation audit. It does not claim to have re-reviewed every line of all 332 active root-level C translation units. The dated module review and subsystem tests are useful evidence, but implementation claims must still be verified against current source and focused tests before any code is moved or behavior is changed.

## Repository inventory

At the audit baseline:

| Inventory | Count |
|---|---:|
| Tracked blobs/files | 858 |
| Markdown files | 57 |
| C source files across the tree | 403 |
| Root-level C translation units | 332 |
| Root-level C headers | 335 |
| Python files | 14 |
| Files under `tests/` | 47 |
| Files under `docs/` | 31 |
| Files under `research/` | 35 |
| Files under `experiments/` | 17 |
| Registered modules | 273 |
| Makefile C test binaries | 43 |
| Scripted smoke test | 1 |

The 403 C files include archived and experimental sources. The active source manifest contains the 332 root-level C files; the archived research/experiment trees are not part of that application source list.

Of the 332 root C files and 335 root headers, 330 filename stems have both a `.c` and `.h` file. Two root C files have no same-stem header, and five headers have no same-stem C file. This is a filename-pair inventory only; it does not imply that every pair is a module or that every header is public API.

The generated module maturity inputs classify the 273 registered entries as:

| Maturity | Count |
|---|---:|
| Supported (narrow tested contracts) | 18 |
| Experimental | 236 |
| Placeholder | 18 |
| Optional integration | 1 |

These labels describe maturity, not the project's long-term architectural ceiling. Experimental and placeholder modules are not deletion candidates merely because they are incomplete.

The current main commit has a successful GitHub Actions run. At the time of this audit there are no open pull requests and 15 open issues.

## Findings

### 1. The root source directory is the largest structural problem

The root contains 332 C translation units and 335 headers, alongside project documentation, build files, generated artifacts, and repository metadata. This makes the root difficult to navigate and hides subsystem boundaries.

However, the current build tooling intentionally enforces this layout:

- `build_support/check_source_manifest.py` compares the source manifest with root-level `*.c` files.
- `build_support/sources.txt` is the canonical application source list; `sources.mk` is generated from it.
- The registry generator discovers headers at the repository root.
- Registry generation, include conventions, Makefile rules, and the Windows build all need to be considered together.

**Recommendation:** design a target source layout first, then migrate one coherent subsystem at a time. Do not move hundreds of files in one mechanical commit.

### 2. There are apparent orphan and placeholder paths

The following paths contain only tiny placeholder text rather than maintained source or build configuration:

- `source/main.c`
- `src/main.c`
- `cmake/cmake`
- `data/data`
- `lib/lib`
- `libraries/libraries`
- `make/make`

Root `list.txt` appears to be an old file inventory that lists a different source set; code search found no consumer beyond the file itself. The canonical build manifest is `build_support/sources.txt`.

**Recommendation:** verify Git history, references, and intended future use before removing these paths. If they are genuinely abandoned, remove them in a dedicated, reviewable cleanup change—not as part of a source migration.

### 3. Documentation has useful separation, but its ownership boundaries are not consistently followed

The repository already has a strong documentation index and a written one-canonical-owner rule. The main problem is drift and overlapping documents, not a total absence of structure.

The current documents fall into distinct roles:

| Role | Current owner(s) | Audit direction |
|---|---|---|
| Public identity and onboarding | `README.md`, `VISION.md` | Keep distinct: README explains the project; VISION preserves the north star. |
| Intended architecture | `ARCHITECTURE.md`, subsystem design documents | Keep revisable; avoid copying implementation status into every design. |
| Current implementation map | `SYSTEM_MAP.md`, `docs/PROTOCOLS.md`, `docs/PERSISTENCE.md` | Keep these as implementation-facing references and verify them against code. |
| Build and verification | `docs/BUILD_AND_TESTING.md`, `EVALUATION.md` | Keep commands and counts derived from the Makefile/CI where practical. |
| Module inventory | Generated `MODULES.md`, `MODULE_MATURITY.md` | Preserve generator ownership; do not hand-edit generated lists. |
| Research and proposals | `docs/RESEARCH_PROGRAM.md`, `KNOWLEDGE_SUBSTRATE.md`, `docs/COGNITION_UPGRADE.md`, `docs/NERVOUS_SYSTEM.md`, and related records | Preserve competing hypotheses and label implementation status. |
| Historical assessments | `ASSESSMENT.md`, `docs/PROJECT_ASSESSMENT.md`, dated audit records | Preserve as history; do not use snapshots as live status. |
| Work tracking | GitHub issues/PRs, `ROADMAP.md`, `TODO.md`, `SUGGESTIONS.md` | Keep issues authoritative; `TODO.md` is a navigation page, not a status mirror. |

### 4. Several documentation files overlap and should be reconciled

These are consolidation candidates, not automatic deletion decisions:

- `docs/CODING_STANDARD.md` and `docs/C_ENGINEERING_STANDARD.md` both present themselves as the repository-wide C engineering standard and cover substantially similar topics. Establish one canonical standard; preserve any unique requirements from the other.
- `docs/CODE_DOCUMENTATION_STANDARD.md` is narrower and should remain a distinct reference for comments, ownership, and public declarations.
- `docs/REPOSITORY_DOCUMENTATION_STANDARD.md` governs documentation across file formats and should remain separate from C coding rules.
- `CONTRIBUTING.md`, `docs/AGENT_GUIDE.md`, `docs/AGENT_COLLABORATION.md`, `CHAT.md`, and `DISCUSSION.md` have adjacent but different audiences. Make CONTRIBUTING the entry point and organize the detailed agent, collaboration, chat, and decision procedures under one clearly indexed area. Do not erase their distinct safety and decision rules.
- `AGI_FIX_SUGGESTIONS.md` is explicitly historical; `SUGGESTIONS.md` is the current curated proposal list. Preserve the historical record but make the distinction unmistakable.
- `ASSESSMENT.md` is a frozen historical audit; `docs/PROJECT_ASSESSMENT.md` is also revision-scoped. Keep dated evidence, but avoid presenting either as a live dashboard.
- `TODO.md` says issues are authoritative but manually repeats their status. Its current contents already conflict with newer issue updates. Prefer a short issue-tracker pointer or a generated snapshot over a hand-maintained second backlog.

### 5. Documentation drift is already measurable

Examples verified against current files and issue records:

- `EVALUATION.md` says there are 37 C test binaries; the current Makefile defines 43, plus the scripted smoke test.
- `docs/PERSISTENCE.md` still lists the retired `./agi -i` and `./agi -a` invocations.
- `docs/COGNITION_UPGRADE.md` still describes interactive `-i` and separate `-a` paths in its current-code section, despite the unified launch work. Its issue references and some implementation details also need a current-source pass.
- `TODO.md` reports older message-handler counts and says cognition persistence is absent; newer issue #55 records three real handlers, and issue #19 records that the state coordinator saves nine stores including cognition and the knowledge graph.
- `TODO.md` also retains references to old draft PRs and older work estimates. Issue #10's body still describes missing initializers even though the registry generator now covers those mappings; its remaining API-migration scope should be made explicit.
- `docs/NERVOUS_SYSTEM.md` explicitly grounds itself in a pre-rename, 280-module snapshot. Its design material may remain useful, but the historical implementation map must not be mistaken for current behavior.
- Open issues #15, #16, and #17 still describe the absence of a system map, generated registry chains, and generated module index, although those artifacts and generators now exist. Issue #20 is different: it records that the registry-capacity handling was improved but says the regression assertion from PR #106 still needs to reach main. Refresh these issue descriptions individually; do not close #20 until its test is verified on main.
- Issue #79 records that main branch protection is not configured. The available maintenance connection cannot change that repository-admin setting.

**Recommendation:** do a documentation-truth pass before moving files. Fix the current references, update the canonical map, and preserve dated findings as historical records.

### 6. Generated artifacts already have a useful single-source discipline

The source manifest, generated Makefile include, registry chains, module index, and maturity inventory have explicit generators and freshness checks. This is a strength to preserve.

Do not consolidate generated files by hand or create parallel inventories. Any future directory migration must update the generators and their checks so that one authoritative input remains for each derived artifact.

### 7. Research and archive directories should remain first-class

The archived legacy module, transport, and goal-manager trees each have README files explaining why the code was isolated and what evidence would justify reconsideration. The legacy remote experiment explicitly warns that its code is incomplete and excluded from the build.

This is the right preservation model: archive material with provenance, status, build participation, and reconsideration criteria. Do not merge these prototypes into active modules merely to reduce directory count, and do not delete them solely because they are disconnected.

### 8. Test coverage and module maturity must remain separate concepts

The current Makefile runs 43 C test binaries plus one scripted smoke test. The module maturity inventory marks only 18 modules as supported, and that support is limited to tested component contracts. A green build does not establish behavioral completeness across 273 registered modules.

Keep the evidence vocabulary explicit. A future file reorganization must preserve test ownership and ensure that every moved source remains in the intended build/test set.

## Professional engineering standards baseline

The target is not a fashionable directory tree for its own sake. It is a maintainable, auditable C11 research repository with predictable builds, explicit ownership, traceable changes, and room for experimentation. Apply the following standards proportionately; do not add process or tooling that the project cannot maintain.

### Repository governance and change control

- Keep `main` protected through repository settings when an administrator can configure it: require pull-request review, required CI checks, stale-approval dismissal after new commits, and no force pushes or deletion.
- Keep substantial work on focused topic branches. Use draft PRs for work in progress and require a human review for architectural, security-sensitive, or irreversible changes.
- Use a PR template that records purpose, scope, affected modules, compatibility/build impact, preservation impact, tests run, and rollback considerations.
- Add `CODEOWNERS` only after maintainers explicitly identify owners; never infer ownership from commit history or agent identity.
- Keep issue/PR tracking authoritative. Avoid parallel manually maintained task databases.

### Build, portability, and reproducibility

- Preserve C11 as the declared language baseline unless a separately reviewed decision changes it.
- Keep POSIX and Windows/MSVC build paths in parity. A source-layout change is incomplete until both build descriptions, include paths, registry discovery, generators, and CI use the same canonical source inventory.
- Retain a single authoritative source manifest and generate derived build lists from it. Do not maintain separate handwritten source lists for Make, MSVC, tests, and registry tooling.
- Keep the core build and tests offline-capable. External providers and optional integrations must remain opt-in and must not become required for the default build.
- Pin CI toolchain/runtime dependencies where practical; record compiler versions and exact commands for release or migration verification.
- Require clean builds and incremental-build checks so stale artifacts cannot hide missing dependencies.

### Code quality and API discipline

- Treat the existing `.editorconfig` and `.clang-format` as the formatting baseline; apply formatting only to files intentionally touched, not as a repository-wide churn pass.
- Preserve strict compiler diagnostics (`-Wall -Wextra -Wpedantic -Werror` where supported) and run AddressSanitizer/UndefinedBehaviorSanitizer jobs on supported CI platforms.
- Keep public interfaces explicit. Distinguish public headers from implementation-private headers based on actual consumers and ABI/API expectations, not filename alone.
- Document ownership, lifetime, error behavior, thread-safety, and failure modes for cross-module APIs where applicable.
- Avoid speculative abstraction layers and broad rewrites. Prefer small changes with measurable benefits and stable contracts.

### Testing, evidence, and release confidence

- Every behavior change needs focused tests; every structural move needs proof that the same source remains in the intended build/test sets.
- Run the narrowest relevant test first, then the full repository checks required by the affected subsystem.
- For moves, compare pre/post inventories and verify no module or tracked source/header disappeared. Review rename detection and inspect any reported deletion explicitly.
- Keep module maturity, test coverage, and implementation status separate. A passing build does not imply that all registered modules are supported or complete.
- Report exact commands and outcomes. Mark checks as passed, failed, skipped, or unavailable; never describe unrun checks as successful.
- Keep generated artifacts generator-owned and add freshness checks whenever a new generated inventory is introduced.

### Security and supply-chain hygiene

- Keep CI permissions least-privilege; the current workflow's read-only contents permission is a good baseline.
- Do not commit credentials, tokens, private prompts, personal data, or machine-specific secrets. Use documented secret handling only for optional integrations.
- Review third-party actions and dependencies deliberately; pin high-risk CI actions/dependencies to immutable versions or hashes where feasible and document update policy.
- Add security reporting and dependency-scanning workflows only when maintainers can triage their output. Avoid noisy, unowned scanners that create false confidence.

### Documentation and decision records

- Keep one canonical owner for each current contract and link to it elsewhere.
- Label documents as current behavior, intended architecture, proposal, research hypothesis, or historical snapshot.
- Record significant architecture choices as short Architecture Decision Records (ADRs): context, decision, alternatives, consequences, status, and date.
- Keep generated module and maturity inventories generator-owned; preserve dated inventories as historical evidence rather than silently rewriting them.

These are the repository's target practices, not a claim that every governance setting or security control is already enabled. The existing CI already provides a useful foundation: schema and Markdown checks, POSIX build/tests, offline-core checks, sanitizers, Windows/MSVC coverage, focused integration tests, and deterministic evaluation-runner tests.

## Module preservation contract

The following rules apply to this PR and every reorganization step until the maintainer explicitly approves a separate retirement proposal:

1. **No module deletion.** Do not delete, retire, merge away, overwrite, or replace any registered, experimental, placeholder, optional, archived, or unregistered module as part of folder reorganization.
2. **No silent scope reduction.** Do not remove source files from the canonical build manifest or registry to make a move easier. Any intentional change to build participation must be separately explained and reviewed.
3. **Inventory before and after.** Capture the baseline module registry, maturity classification, tracked source/header paths, and source-manifest entries before each migration. Produce a machine-checkable comparison after it.
4. **Preserve provenance.** Keep research notes, design alternatives, historical assessments, and archived prototypes with their provenance and status.
5. **Move, do not rewrite.** A structural migration should be path-only wherever possible. If a code edit is required to update includes or build metadata, keep it mechanically narrow and explain it separately.
6. **No filename-based classification.** A module's destination must be based on inspected responsibilities, include relationships, registry membership, build membership, tests, and maintainers' knowledge—not just its name.
7. **No cleanup bundled with moves.** Orphan-looking paths, duplicate-looking modules, tiny placeholders, and old inventories remain untouched until a separate explicit decision.
8. **Stop on uncertainty.** If ownership or destination is ambiguous, leave the file in place and record it as unclassified rather than guessing.

The baseline counts in this audit are a dated snapshot, not a quota. Future checks must compare against the actual pre-migration commit, because the project may legitimately add modules while this plan is underway. A successful preservation check means every baseline module remains represented and every newly added module is accounted for; it does not require the total count to remain frozen forever.

## Destination rules for a future source migration

Use these as placement principles, not an automatic filename-to-folder map:

- `src/app/`: process entry points, CLI/terminal/TUI hosts, application composition, and user-facing command flows.
- `src/runtime/`: lifecycle, scheduling, reactor/event loop, dispatch, routing, registry, module loading, and runtime coordination.
- `src/platform/`: operating-system, process, filesystem, socket, shared-memory, clock, and hardware-specific adapters. Keep portable interfaces separate from platform implementations when that boundary is real.
- `src/modules/<family>/<module>/`: independently owned capability modules, grouped by demonstrated subsystem boundaries. Prefer keeping a module's implementation and private header together.
- `src/shared/`: small, stable primitives used by multiple layers and not owned by one capability. Avoid turning this into a miscellaneous dumping ground.
- `include/`: only headers that are intentionally supported as cross-subsystem/public interfaces. Do not move every header here by default.
- `tests/`: tests grouped by contract or subsystem while retaining clear mapping to the implementation under test.
- `build_support/`: canonical manifests, generators, validators, build helpers, and migration/inventory verification scripts.
- `research/` and `experiments/`: preserve disconnected prototypes, alternative hypotheses, and non-production experiments with explicit build status and provenance.

A file may stay at the repository root temporarily if its correct owner is not established or the build migration is not ready. A correct, evidence-backed destination is more important than completing the move quickly.

## Proposed target organization

This is a starting proposal for discussion, not an approved migration plan:

```text
/
  README.md
  VISION.md
  CONTRIBUTING.md
  AGENTS.md
  LICENSE
  build files and repository configuration
  src/
    app/          application entry points and interface hosts
    runtime/      lifecycle, scheduler, reactor, transport, registry
    platform/     operating-system and hardware adapters
    modules/      independently organized capability modules
    shared/       small, genuinely cross-cutting primitives
  include/        stable public headers, if separation proves useful
  tests/          tests organized by subsystem or contract
  build_support/  generators, validators, source/build manifests
  schemas/
  benchmarks/
  docs/
    README.md
    architecture/
    reference/
    development/
    collaboration/
    research/
    history/
  research/       preserved research prototypes and retired implementations
  experiments/   isolated experiments, clearly excluded from supported builds
```

The eventual structure must allow new module families and entirely new architectural paradigms. The directory taxonomy must not dictate what kinds of cognition, memory, learning, or execution can exist. Co-located source/header files may be preferable for independently replaceable modules; stable public interfaces can be separated only where there is a demonstrated need.

## Recommended sequence

1. **Truth and ownership pass:** refresh stale current-behavior docs, reconcile issue descriptions, identify the canonical owner for every major topic, and remove contradictions. No source moves.
2. **Documentation consolidation:** resolve duplicate C standards, organize collaboration guidance, clarify historical assessments, and replace stale manual TODO mirroring. Preserve research and decision history.
3. **File ownership map:** classify every root source/header as application, runtime, platform, shared primitive, active module, generated artifact, test support, or unclassified research. Validate each classification with includes, callers, registry membership, build membership, and tests.
4. **Build-system migration design:** update the source manifest format, Makefile, Windows build, registry/header discovery, generated files, include paths, and CI checks as one tested design before moving code.
5. **Incremental source migration:** move one subsystem per PR, preserving behavior and reviewing each diff for accidental edits. Keep compatibility shims only where they solve a real migration need.
6. **Preservation verification:** compare registered modules, maturity records, tracked source/header paths, and canonical build-manifest entries against the pre-migration baseline. Do not delete or retire modules in this program phase.
7. **Final verification:** clean POSIX build, full tests, sanitizers, Windows build, offline checks, generated-file freshness, Markdown links, and a fresh tree/source ownership audit.

## Preservation rules

- No mass deletion based on names, line counts, registration, or lack of current callers alone.
- No module deletion, retirement, merging-away, or replacement during this reorganization. Any future retirement requires a separate explicit maintainer decision and PR.
- No rewriting historical audits to make them appear current; add corrections and superseding evidence.
- No collapsing distinct research hypotheses into one consensus document.
- No architecture or directory taxonomy that prevents future paradigms.
- No generated-file edits outside their generators.
- No source moves in this audit PR. Future source moves are allowed only after the build and registry tooling is migration-ready, and must be split into reviewable subsystem PRs.
- No orphan, placeholder, or duplicate cleanup bundled with source moves; preserve all such files until separately authorized.
- Every PR must state what was moved, what behavior changed (ideally none for structural moves), and the exact verification run.

## Decisions still required

Before structural migration begins, review and approve:

1. The proposed high-level source and documentation organization.
2. Whether to co-locate module headers with implementations or maintain a public `include/` tree.
3. The canonical C engineering standard and collaboration-document ownership.
4. Whether `TODO.md` should become a pointer, generated report, or be retired.
5. The future policy for tiny placeholder paths and obsolete `list.txt`; for this migration, preserve them unchanged.

Until the build-system migration design and file-by-file ownership map are reviewed, this PR recommends standards, documentation reconciliation, and inventory verification only. Source relocation should follow in focused PRs; deletion and retirement are out of scope.


## Current inventory refresh — 2026-12-29

The preceding audit is historical, not current status. Counts below were refreshed from the recursive Git tree and current default-branch files on 2026-12-29. They describe tracked blobs and paths, not runtime reachability or capability.

| Inventory | Current count |
|---|---:|
| Tracked files (Git tree blobs, including this cleanup plan and alias retirement) | 1,027 |
| Root-level C translation units | 348 |
| Root-level C headers | 355 |
| Root-level C and header files | 703 |
| Same-stem C/header pairs | 346 |
| C files without same-stem headers | 2 |
| Headers without same-stem C files | 9 |
| Markdown files | 86 |
| Files under docs/ | 59 |
| Files under tests/ | 146 |
| Files under build_support/ | 14 |
| Files under research/ | 35 |
| Files under experiments/ | 17 |
| Canonical application source entries | 348 |
| Makefile test-list entries | 133 |
| Distinct Makefile test-list entries | 132 |
| Makefile size | 140,477 bytes / 631 lines |
| Makefile cluster source groups | 43 |
| Open pull requests at audit time | 27 |
| Open issues at audit time | 13 |

The one-file placeholder paths source/main.c, src/main.c, cmake/cmake, data/data, lib/lib, libraries/libraries, and make/make, plus the obsolete root list.txt, have now been removed in this cleanup branch after inspection. The current tree has no remaining one-file nested directories. Each placeholder contained only a short literal token (for example, idk, data, or lib); path history showed last substantive commits in 2024; repository search found no code/build consumers beyond the audit itself. The two nested .c files were not in the root-level application manifest. This retires scaffolding only, not registered modules or active application sources.

### Current findings

1. **Crowded root:** 703 root-level C/header files dominate navigation. A filename-only comparison finds 346 same-stem C/header pairs, 2 C files without same-stem headers, and 9 headers without same-stem C files; these are not orphan classifications. The source-manifest checker requires root-level C filenames and registry generators discover root headers. The runtime-boundary checker also scans only root-level C/headers, so a move could silently bypass its archive guard. The MSVC planner flattens object names to basenames and snapshots only root headers, so nested same-basename sources would collide and nested header changes would be missed. Relocation requires coordinated path-aware manifests, explicit application source roots for boundary checks, stable relative object paths, recursive header tracking, POSIX/Windows builds, registry generation, and test changes.
2. **Module maturity:** the canonical registry contains 269 unique entries. The generated maturity manifest explicitly classifies 18 as supported (narrow test-backed contracts), 18 as placeholders, and 1 as optional integration; the remaining 232 inherit experimental status. This is a more honest capability boundary than treating registration or message-handler presence as support.
3. **Makefile complexity:** 140,477 bytes and 631 lines; 43 cluster source groups feed many test link rules. TEST_BINS contains one duplicate tests/test_interface_handlers entry. PR #264 already owns that fix; revalidate its stale base and avoid a parallel change. Audit dependencies before restructuring clusters.
4. **Stale test count:** EVALUATION.md previously said 37 C test binaries; current Makefile lists 133 entries and 132 distinct targets. Makefile remains canonical.
5. **Duplicated C policy:** CODING_STANDARD.md and C_ENGINEERING_STANDARD.md both claimed to be repository-wide standards. Unique rules are now consolidated in the latter; the former is a compatibility pointer.
6. **Stale task mirrors:** TODO.md manually duplicated GitHub issue status and contained 2026-12-06 counts and retired launch options. It is now a short pointer to Issues, ROADMAP, SUGGESTIONS, and the concepts/assessment records.
7. **Unintegrated alias scaffold:** module_alias.c/.h exposed a 17-entry alias table and node-bus descriptor API with only a self-contained test; repository search found no production callers, and its documentation explicitly deferred production registration. The scaffold, standalone test, and build entries were removed instead of carrying an unused compatibility layer.
8. **Historical module audit risk:** KEYSTONE_MODULES.md and KEYSTONE_PRUNE.md rely on a 2026-12-20 audit base and contain stale candidate classifications. Their headers and docs index now mark them as historical and non-authoritative; no retirement decisions are implied.
9. **Stale implementation guidance:** SYSTEM_MAP.md, PERSISTENCE.md, and MODULE_CONTRACT.md contained retired terminal/REPL paths or outdated maturity policy and have been corrected; NERVOUS_SYSTEM.md now explicitly labels its 273/268 counts as historical. EVALUATION.md still contains a seven-job CI count, a 37-test count, and pre-persistence-wiring claims. PR #264 already owns its evaluation rewrite, but its old base must be revalidated against current main before merge. The build guide's eight-job count and CLI examples are being corrected in PR #306 to avoid overlapping edits here.
10. **Parallel-work congestion:** 27 open PRs and 13 open issues at refresh time. Prioritize overlap detection, sequencing, and focused changes over speculative module expansion.
11. **Preservation constraint:** the previous audit prohibited module deletion and warned against bulk moves. Those constraints remain; this refresh does not authorize module retirement.

### Audit limits

This is a path/build/documentation/collaboration inventory, not a line-by-line review of 349 C files or 356 headers. No module is declared dead based on filename, line count, registry count, or absence of an obvious direct caller. Behavioral review remains subsystem-scoped and test-backed.

### Active cleanup plan

See [Repository simplification plan](REPOSITORY_CLEANUP_PLAN.md) for phases, proposed boundaries, preservation rules, and completion gates.
