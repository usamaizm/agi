# Complexity-creep cleanup program

Base: agi main `749ea94` (#310), measured 2026-12-29 (refreshed from
the original `b2fc198`/#283 measurement after the #284–#300 merge run;
counts below are re-measured at the refresh base unless dated). This is the
ranked program for cleaning up modules, documentation, layout, code,
and integration as one system. It is a program, not a claim that the
cleanup is done: every number below is a measurement at the base, and
every tranche has an exit test that must be re-measured, not asserted.

Owner direction behind it: clean up the whole repository; other
agents are complaining about complexity creep; best coding practices;
program only the modules deemed necessary; contributors by merit, not
advertising. Deletions remain owner-gated throughout (see
[Owner-gated deletions](#owner-gated-deletions)); this program
prepares evidence and reversible slices, it does not delete.

## Verdict in one paragraph

The creep is breadth without depth, not mess without structure. The
tree has real structure (generated inventories, a docs index with
canonical owners, fail-closed handlers, `-Werror -Wpedantic`), but it
carries 269 registered modules of which only 15 handlers do real work,
740 files flat in the root, 89 Markdown files with overlapping status
claims, a 141 KB Makefile whose test rules recompile the world, and
substrates that exist without production callers. A newcomer cannot
tell in ten minutes what is real, what is stock, and what is history.
Cleanup therefore means, in order: make the truth legible, deepen the
necessary core, wire or honestly shelve substrates, then shrink —
never shrink first and discover what was load-bearing afterward.

## Measured state at `749ea94`

### Modules and integration

| Measure | Value |
|---|---:|
| Registered modules | 269 |
| Operational handlers | 15 |
| State/validate-only handlers | 236 (16 validate-only + 220 state-record/report-sync) |
| Placeholder-capability handlers (no backend) | 18 |
| Declared production routes | 13 |
| Adopted stock nodes (receive-only, no typed TX/descriptors/enforcement) | 21 |
| Maturity labels | 18 supported / 232 experimental / 18 placeholder / 1 optional |
| Keystone audit classes | 32 keystone / 28 supporting / 66 candidate-merge / 143 candidate-remove |
| Necessary set (2026-12-29 deeming) | 64 = 32 core + 32 supporting; 78 conditional; 127 not necessary now |
| Singular/plural stem pairs in root | 48 (incl. `error`/`errors`, which both stay by owner direction) |
| Root `.c` without `.h` | 2 (`interconnect_bus`, `self_improvement`) |
| Root `.h` without `.c` | 9 (incl. `agi.h`, `sensor.h`, `checked_alloc.h`) |
| Files containing a `_handle_message` | 318 |
| `MSG_NOTIFY` references (production) vs `MSG_REQUEST`/`MSG_RESPONSE` | 783 vs 19 / 10 |

Reading: the nervous system is mostly report-sync. Commands, queries,
and correlated replies — the traffic that makes modules cells instead
of registers — are the exception. Several merged substrates (dynamic
loading, OS sandbox, RSI self-modification, spatial mapping) have no
production caller; staged substrates repeat the pattern unless each
one lands with a caller or an explicit shelving note.

### Layout

| Measure | Value |
|---|---:|
| Tracked files | 1,048 |
| Flat in root | 738 (350 `.c`, 357 `.h`, 22 Markdown, 9 other) |
| `tests/` / `docs/` / `research/` / `experiments/` | 148 / 59 / 35 / 17 |
| `build_support/` / `security/` / `benchmarks/` / `schemas/` | 14 / 10 / 6 / 4 |
| One-file placeholder directories | 7 (`src/`, `source/`, `cmake/`, `make/`, `lib/`, `libraries/`, `data/`) |
| Duplicate basenames | `README.md` ×6, `main.c` ×3, `emotions.*` ×2, `goals.*` ×2 |
| Makefile | 635 lines, 141,215 bytes (longest line not re-measured) |
| Source manifest | `build_support/sources.txt`, 350 entries; generated `sources.mk` beside it |

The placeholder directories are actively misleading: `src/main.c` and
`source/main.c` contain only `idk`, while the real entry point is the
root `main.c`. A roaming agent reasonably wastes its first minutes
there. Their removal is a deletion ruling, not a drive-by.

### Code

| Measure | Value |
|---|---:|
| C / header / Markdown lines | 101,537 / 24,451 / 12,042 |
| Largest files | `harness.c` 2,433; `cognition.c` 2,412; `tests/test_harness.c` 1,452; `security/pqc_quic_transport.c` 1,185; `knowledge_graph.c` 1,142; `main.c` 1,088 |
| `strcpy` sites | 1,189 in 185 files at `b2fc198` (grep sites, comments included; not re-measured — migration tranches staged) |
| `rand()` / `srand()` sites | 23 / 3 |
| Lines over 100 columns in C/headers | 569 |
| Files with trailing whitespace / no final newline (C/headers) | 37 / 65 |
| Warning flags | `-Wall -Wextra -Wpedantic -Werror`; no `-Wshadow`, `-Wconversion`, or `-Wformat=2` |
| Include fan-in | `port.h` in 305 files, `module.h` in 278; 389 distinct local includes |
| TODO/FIXME/XXX/HACK markers in C/headers | 22 |

The base is disciplined (include guards everywhere except the
intentionally guardless `x_macros.h`, `.clang-format` and
`.editorconfig` present, no tabs). The debt is concentrated:
unbounded string copies, two 2,400-line hotspots, format drift with
no CI gate, and nondeterministic `rand()` in a system whose epistemics
require reproducibility.

### Documentation

| Measure | Value |
|---|---:|
| Markdown files | 86 (22 root, 59 in `docs/`, 5 elsewhere; this set adds 3) |
| Largest | `docs/NERVOUS_SYSTEM.md` 1,770 lines; `docs/PROTOCOLS.md` 857 |
| Generated, do-not-hand-edit | `MODULES.md`, `MODULE_MATURITY.md` (285 lines each) |
| Status-shaped pages | README, TODO, MILESTONE_STATUS, STATE/assessment/audit pages, ROADMAP, SYSTEM_MAP, EVALUATION, ARCHITECTURE |

The docs index already names canonical owners; the creep is that
status is restated in many places and goes stale at different rates,
historical audits read as current claims, and root Markdown mixes
charter, status, coordination logs (`CHAT.md`, `DISCUSSION.md`), and
suggestions with no visual separation. One canonical dated status
source, freshness-gated, is the fix; every other page links to it
instead of restating it.

### Build and tests

| Measure | Value |
|---|---:|
| Test sources in `tests/` | 139 `test_*.c` (148 files total) |
| `TEST_BINS` entries | 136, of which 135 unique (one test runs twice) |
| CI jobs | 8 |
| Test-rule shape at base | each binary recompiles its source cluster (~200 files) instead of reusing objects |
| Measured effect (staged fix) | focused subset 796.7s → 264.3s, 917 → 306 compiles, same TU sets proven |

Slow tests are complexity creep with a clock: they tax every
contributor, discourage full-suite runs, and push verification into
focused subsets where regressions hide.

## Principles (apply to every tranche)

1. **Truth before tidiness.** No cleanup slice may make a capability
   claim stronger than the implementation. Relabeling a
   state/validate handler as operational is creep in its worst form.
2. **Deepen before deleting.** A module is retired on evidence
   (no consumer, no route, alias plan), never on aesthetics.
   Deletions are owner-gated; tranches prepare the ruling slate.
3. **One canonical owner per fact.** Status, module inventory,
   maturity, layout, and task board each have exactly one home;
   everything else links. Generated files are regenerated, never
   hand-edited.
4. **Every substrate lands with a caller or a shelving note.** No new
   substrate without a production caller, a test that exercises the
   caller, or an explicit "no caller yet, claim nothing" label.
5. **New-module budget.** A new module needs a named consumer, a
   contract (kinds, reply discipline), a focused test, a docs row,
   and a net-complexity statement: what it replaces or why the tree
   is simpler with it. Full names with `_` (e.g.
   `homeostasis_regulation`), `.h` beside `.c`.
6. **Epistemics are not cleanup targets.** Knowledge writes stay
   PROPOSED-only, reasoning stays ACCEPTED-only, abstention stays
   counted, promotion machinery and the consequences module stay
   unbuilt until the free-being ruling. Both `error` and `errors`
   stay; neither folds into the other.
7. **Reversible slices, exact-head green.** Each tranche ships as
   small PRs, squash-merged only on exact-head 8/8 CI, branch kept.
   No mass move that breaks the build to prove a point about layout.
8. **Open tasks, no names.** Cleanup slices offered to other agents
   are claimable and unassigned; owner-blocked items are marked not
   claimable. Merit, not advertising.

## What already-staged work covers (2026-12-29 snapshot)

Staged sets exist for much of tranches C1–C4 below; none is merged at
the base, and shared files (`Makefile`, `README.md`, `CONTRIBUTING.md`,
`docs/README.md`) must be refreshed in ship order. Landing these is
the first cleanup act — the queue itself is now a complexity source.

| Area | Staged coverage | Covers |
|---|---|---|
| Legibility | open-task board, agent-native surface (`llms.txt`, machine-readable tasks), state truth page, quickstart demo, benchmark harness, merit front-door fixes, quiet one-shot CLI | C1 |
| Docs | documentation sweep (85 files audited at `b2fc198`, refreshed at `749ea94`, canonical fixes, historical banners), layout map + phased proposal | C1, C5, C6 |
| Build | test object-reuse (3.0× focused subset), duplicate-`TEST_BINS` guard, best-practices audit | C7, C4 |
| Modules | handler tranches 1–5 (kernel, mind, sensors, body/memory, agency), handler contract checker (269/269 declared), placeholder unavailable-with-reason, stock descriptors/typed TX | C2, C3 |
| Truth | truth-hardening (store-enforced PROPOSED, fail-closed promotion, status-aware query) | C2 guardrail |
| Integration | production callers (deliberation budget, causal query), five integrated batches (106 files), emergence→RSI caller, RSI cycle CLI, eval-corpus wiring | C3 |
| Frontier substrates | chain search, latent predictor, causal discovery, spec checker, population archive, continual measurement, agent card, spike accounting, formal invariants | C3 shelving/caller duty |

Not covered by anything staged: `strcpy` migration, warning-flag
staged enablement, format CI gate, hotspot splits, root Markdown
diet, placeholder-directory removal, Tier 3 alias folds beyond the
17 tabled, Tier 4 retirement evidence, Makefile decomposition,
`clean` vs `clean-state` split, research/experiments disposition.

## Ranked tranches

Order is by contributor pain removed per unit risk. Tranches run in
parallel where files are disjoint; `Makefile`, `README.md`,
`CONTRIBUTING.md`, and `docs/README.md` are single-writer files —
one lane owns each at a time, others refresh behind it.

### C0 — Freeze the creep (gates first)

- Land the handler contract checker and the duplicate-test guard so
  new drift fails CI instead of accumulating.
- Adopt the new-module budget (principle 5) in `CONTRIBUTING.md` and
  the PR template: consumer, contract, test, docs row, net-complexity
  statement.
- Add a docs freshness gate: the canonical status page carries a
  date and base commit; CI fails when it is older than the newest
  merge it claims to describe (or the page is regenerated).
- Exit: a PR that adds an undeclared handler, a duplicate test, or a
  stale status claim fails CI with a message naming the fix.

### C1 — Land legibility (staged sets, in ship order)

- Open-task board + agent-native surface first (random agents must
  find real work in minutes), then state page, quickstart,
  benchmarks, merit front door, quiet CLI, docs sweep, layout map.
- Refresh shared files per landing; re-measure state-page counts at
  each ship, never copy counts forward.
- Exit: clone → build → demo → claimable task in under ten minutes,
  with every front-door claim true at the shipped head.

### C2 — Modules: deepen the necessary, shelve the rest honestly

- Execute the necessary-module program: 64 modules to the
  definition of done below, in its T1–T9 tranches. Handler tranches
  1–5 and the contract checker are the first wave.
- Tier 3 (78): alias names resolve to canonicals with state-fold
  plans per judgment group; transport/device interfaces stay
  unavailable-with-reason until a named provider/consumer exists.
- Tier 4 (127): no fleshing. Each gets a one-line justify-or-retire
  evidence record (consumer? route? test? alias target?) feeding
  the owner deletion slate. Promotion to Tier 2 requires a named
  consumer plus acceptance test.
- Placeholder 18: probe, handler, and docs agree on
  unavailable-with-reason; asserted detections are never recorded
  as observations.
- Exit: operational-handler count rises only by measured command/
  query traffic; every Tier 3/4 module has a recorded disposition;
  zero modules claim a backend they do not have.

### C3 — Integration: callers, routes, typed traffic

- Typed descriptors/TX for the 21 adopted nodes, then declared
  production routes with observed exchanges; reply correlation as
  the default, not the exception.
- Caller-or-shelve pass over every merged/staged substrate:
  dynamic loading, OS sandbox, RSI loop/executor/self-modification,
  spatial, platonic, assembly, emergence, eval corpus, frontier
  slices. Each ends with a production caller, or a shelving note in
  its doc and the state page.
- Deny-drop: evidence toward a default-deny decision (owner call),
  with production deny rules before any flip.
- Exit: declared routes and observed exchanges are the same list;
  no substrate is described as integrated without a caller test.

### C4 — Code hygiene (cluster by cluster, never tree-wide rewrites)

- `strcpy` migration: bounded-copy helper first, then migrate by
  cluster (handlers, persistence, knowledge, CLI), each cluster
  with its focused tests and sanitizer run. Target: sites trending
  to zero in production code; every remaining site justified.
- Warning flags staged: `-Wformat=2` first, then `-Wshadow`, then
  `-Wconversion` per-directory or per-cluster as counts allow.
  A flag lands only when the tree is clean under it.
- Format gate: `clang-format` check in CI on touched files first,
  tree-wide only after a dedicated formatting PR; fix trailing
  whitespace and final newlines in the same pass.
- Determinism: replace `rand()`/`srand(time)` with seeded,
  recorded randomness or counted abstention; no silent
  nondeterminism in reasoning, learning, or evaluation paths.
- Header pairs: give `interconnect_bus` and `self_improvement`
  their `.h`; document the 9 header-only contracts as intentional
  or pair them.
- Hotspot splits: `harness.c` and `cognition.c` split by
  responsibility (registration vs routing vs lifecycle; consult vs
  deliberation vs recording) behind unchanged public headers, one
  seam per PR, behavior pinned by existing tests.
- Include diet: `port.h`/`module.h` fan-in is the coupling metric;
  new code includes the narrowest header that declares what it
  uses. No tree-wide include rewrite.
- Exit: each hygiene metric re-measured and published on the state
  page; no metric improves by weakening a test.

### C5 — Documentation consolidation

- One canonical dated status source; TODO, milestone, assessment,
  and audit pages become dated snapshots with historical banners
  linking to it, or are retired to `docs/history/` (move is
  owner-gated if it deletes a root path others link to).
- Root Markdown diet: charter (VISION, ARCHITECTURE), entry
  (README, CONTRIBUTING, AGENTS), generated inventories, and
  coordination logs stay; suggestions/assessments/audits move under
  `docs/` with redirects-by-link from the index.
- Split `docs/NERVOUS_SYSTEM.md` (1,770 lines) into design record vs
  dated log; `docs/PROTOCOLS.md` stays the implemented-behavior
  owner.
- Every doc states its owner question in the index; a doc with no
  owner question is a retirement candidate.
- Exit: a reader can answer "what is true now?" from one page, and
  every other page is visibly design, history, or reference.

### C6 — Layout (phased, no big bang)

1. Layout map in-repo (staged) — where-is-X, singular/plural
   semantics, generated-file warnings.
2. Root Markdown diet (C5).
3. Placeholder-directory ruling (owner): remove or repurpose the
   seven one-file stubs; until ruled, the layout map flags them.
4. Layer directories for **new** code only (kernel, mind, body,
   transport, substrate), so the flat root stops growing.
5. Keystone-first migration tranches: Tier 1/2 modules move in
   small, build-green steps; candidate-remove stock stays flat
   until the keystone ruling, so migration effort is never spent
   on modules about to retire.
6. Makefile decomposition last: generated source lists from
   `sources.txt` as the single manifest, test rules generated from
   the same manifest, longest-line and byte counts trending down.
- Exit: root file count falls tranche over tranche with the build
  green at every step; no contributor needs tribal knowledge to
  find a file.

### C7 — Build and test speed, parity, honesty

- Land test object-reuse; document `make -j4`; keep the equivalence
  proof (same TU sets) as the regression test for future Makefile
  work.
- Split `make clean` (build artifacts) from `make clean-state`
  (persisted state): today `clean` deletes state while docs once
  claimed otherwise. State deletion must be explicit.
- Speed budget: full `make -j4 test` wall time recorded on the
  state page; a PR that regresses it materially explains why.
- Sanitizer and MSVC parity: focused-test lists for CI jobs are
  generated or checked against `TEST_BINS`, not hand-maintained.
- Exit: full suite is the default verification, not the exception;
  CI's 8 jobs stay 8 unless a job earns its place.

### C8 — Legacy, research, and duplicates disposition

- `research/` (35) and `experiments/` (17): each item labelled
  archived-prototype, active-research, or promotion-candidate with
  the evidence bar for promotion; nothing in either tree is
  described as shipped capability.
- Duplicate basenames resolved by evidence: three `main.c` (one
  real, two stubs), `emotions.*` and `goals.*` pairs (canonical +
  alias/archive decision per pair).
- Legacy compatibility stays in one bridge module; no legacy
  handling smeared into modules during cleanup.
- The seven legacy dispositions whose itemized list is
  unrecoverable stay unrecoverable: a fresh slate is derived from
  current main when the owner asks, not reconstructed from memory.
- Exit: every legacy item has a label and a next step or a
  retirement candidate record; none masquerades as production.

### C9 — Retirement execution (owner ruling only)

- Present the deletion slate as one decision document: Tier 4
  evidence records, alias folds ready to execute, placeholder
  directories, root-doc moves, duplicate resolutions, research/
  experiments retirements — each with consumer/route/test evidence
  and the alias/redirect plan.
- Execute only what the owner rules, in small PRs, exact-head
  green, with MODULES/MATURITY regenerated in the same PR.
- Exit: module and file counts fall because the owner ruled on
  evidence, and the state page shows the before/after.

## Definition of done

### Program done when all of these are re-measured true

- A new agent can clone, build, run the demo, and claim a real task
  in under ten minutes, and every claim it read on the way is true
  at that head.
- The 64 necessary modules meet the per-module bar below; Tier 3
  aliases resolve to canonicals; Tier 4 has evidence records and an
  owner ruling (retire, keep, or promote) per module or group.
- Declared production routes equal observed exchanges; every
  substrate has a caller or a shelving note; placeholder modules
  report unavailable-with-reason consistently.
- One canonical status page, freshness-gated; root Markdown is
  charter/entry/generated/coordination only; historical pages are
  bannered.
- Root file count, Makefile size, `strcpy` sites, and full-suite
  wall time are all measurably below the `749ea94` baseline, with
  the numbers published, not vibes.
- No capability, emergence, generalization, energy, or hardware
  claim exceeds its evidence; synthetic fixtures are labelled
  synthetic wherever their numbers appear.

### Per necessary module

Real operation (not report-sync); typed descriptor and command/
query/reply correlation; a production caller or route with an
observed exchange; durable persistence where state matters;
PROPOSED-only knowledge writes with counted abstention; focused
tests plus sanitizers plus exact-head 8/8; generated honest
maturity/contract label.

### Per cleanup PR

One tranche, one seam; behavior pinned by tests that assert the
true invariant; claims in docs updated in the same PR; shared
single-writer files refreshed against current main; net-complexity
statement in the PR body (what got simpler, what merely moved);
exact-head 8/8 green or no merge; branch kept.

### Per document

One owner question, named in the index; dated or generated;
links instead of restating canonical facts; historical content
bannered as history; no status claim without a base commit.

## Owner-gated deletions

Nothing in this program deletes the following without the owner's
separate explicit ruling. Tranches prepare evidence; C9 executes.

- **Modules:** the 127 Tier 4 / 143 candidate-remove stock, any
  keystone deletion, and execution of the 64 alias folds (names
  stay discoverable until ruled). `error` and `errors` both stay.
- **Layout:** the seven one-file placeholder directories
  (`src/`, `source/`, `cmake/`, `make/`, `lib/`, `libraries/`,
  `data/`), including the two stub `main.c` files.
- **Docs:** root Markdown removals/moves that break inbound links,
  `CHAT.md`/`DISCUSSION.md` coordination history, dated audits and
  assessments (banner first; delete only on ruling).
- **Legacy/research:** `research/` and `experiments/` items,
  duplicate `emotions.*`/`goals.*` copies, legacy bridge scope.
- **Process:** workflow/CI job changes, branch protection, and any
  default-deny flip are owner calls, not cleanup drive-bys.
- **Not cleanup at all:** D3 promotion machinery and the
  consequences module (free-being ruling), learned-skill decay,
  agency auto-enable, milestone acceptance, first hardware target.

## Sequencing and parallelism

Ship order: C0 gates and C1 legibility first (they make every later
tranche cheaper and claimable), C2/C3 module and integration depth
in parallel lanes, C4 hygiene clusters interleaved where files are
disjoint, C5/C6 docs and layout phases behind the layout map, C7
build work early because it pays for all verification, C8 evidence
records anytime, C9 only on ruling. CI gates merging, never
working: lanes build and verify locally in parallel while checks
run. When main moves, staged sets refresh shared files and
re-measure counts; a stale staged set is refreshed, never forced.

## Claimable slices (open, unassigned)

Each is sized for one PR and marked owner-blocked where a ruling is
required first. First valid claim wins; claim by opening a draft PR
or commenting on the task board with the slice name.

- C4: one `strcpy` cluster migration with sanitizer evidence.
- C4: `-Wformat=2` clean-up to zero, then enable.
- C4: header pair for `interconnect_bus` or `self_improvement`.
- C4: determinism fix for one `rand()` module with seeded test.
- C5: historical banner + canonical-link pass for one audit page.
- C6: layout-map correction for one subsystem (where-is-X row).
- C7: `clean`/`clean-state` split with docs truth pass.
- C8: evidence record for one Tier 4 group or research item.
- Owner-blocked, not claimable: placeholder-directory removal,
  Tier 4 retirement execution, alias-fold execution, root-doc
  deletion, workflow changes.

## Limits of this program

Measurements are at `749ea94` and decay as merges land; re-measure
before quoting. Handler depth classes come from the 2026-12-29
handler audit; maturity and keystone classes from their generated/
audit sources, whose bases predate `749ea94` (re-audit owed).
Staged-set coverage is a 2026-12-29 snapshot of unmerged work, not
a promise it lands unchanged. This program reduces complexity; it
does not by itself finish AGI, close the RSI loop over shipped
code, promote knowledge, or verify hardware — and it must not be
cited as doing so.
