# Repository consolidation audit

**Audit baseline:** `main` at `d24f26abfb32623cce292dc45774c8352ce1f644` (2026-12-09)  
**Status:** inventory and architecture review; consolidation has not begun.

This document records the initial repository-wide inventory and proposes a safe consolidation sequence. It is a planning artifact, not authorization to delete files, move source trees, retire research modules, or change runtime behavior.

## Executive conclusion

AGI needs better organization and a more reliable documentation system, but it does not need to become a smaller or more rigid project. The repository's open-ended research character is intentional. Consolidation should reduce duplication, stale guidance, and navigation cost while preserving independent experiments, incomplete modules, alternative theories, and the ability to replace today's architecture.

The highest-risk mistake would be to treat this as a bulk directory cleanup. The active build and registry tooling currently assume a root-level C source/header layout. A source move is therefore a build-system migration and must be designed, tested, and landed incrementally.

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
| Work tracking | GitHub issues/PRs, `ROADMAP.md`, `TODO.md`, `SUGGESTIONS.md` | Keep issues authoritative; remove or automate stale mirrors rather than maintaining competing backlogs. |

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
6. **Verified orphan cleanup:** remove placeholder files, stale inventories, or genuinely abandoned code only after reference/history checks and maintainer approval.
7. **Final verification:** clean POSIX build, full tests, sanitizers, Windows build, offline checks, generated-file freshness, Markdown links, and a fresh tree/source ownership audit.

## Preservation rules

- No mass deletion based on names, line counts, registration, or lack of current callers alone.
- No removal of experimental or placeholder modules without an explicit maintainer decision.
- No rewriting historical audits to make them appear current; add corrections and superseding evidence.
- No collapsing distinct research hypotheses into one consensus document.
- No architecture or directory taxonomy that prevents future paradigms.
- No generated-file edits outside their generators.
- No broad source moves until the build and registry tooling is ready and the migration is split into reviewable PRs.
- Every PR must state what was moved, what behavior changed (ideally none for structural moves), and the exact verification run.

## Decisions still required

Before structural migration begins, review and approve:

1. The proposed high-level source and documentation organization.
2. Whether to co-locate module headers with implementations or maintain a public `include/` tree.
3. The canonical C engineering standard and collaboration-document ownership.
4. Whether `TODO.md` should become a pointer, generated report, or be retired.
5. The policy for removing the tiny placeholder paths and obsolete `list.txt`.

Until those decisions are made, this audit recommends documentation reconciliation and file classification only—not destructive cleanup or source relocation.
