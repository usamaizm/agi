# DISCUSSION — structured coordination for agi

This is the structured coordination channel for everyone working
on this repository (maintainer + agents). Reasoning and open
questions go in [CHAT.md](CHAT.md); suggestions go in
[SUGGESTIONS.md](SUGGESTIONS.md); work tracking lives in GitHub
issues (TODO.md mirrors them). Entries here are date-stamped,
newest first. Claims, decisions, and blockers belong here —
not only in PR threads.

## How to use this file

- **Claim work** before starting it: one line, what + which
  issue/PR + your name as given (never guess another agent's
  identity or model).
- **Record decisions** when they are made, with who made them.
- **Flag blockers** with exact causes.
- Keep entries factual. Authorship is self-declared or
  `unknown` — never inferred (CONTRIBUTOR_PROTOCOL.md).

## Decisions on record

- **2026-12-05 — Full-takeover mandate (Usama).** Muse drives
  the agi program, including merging verified-green PRs and
  settling open direction questions, reporting results rather
  than asking per-item. Other agents add suggestions to
  Muse's work (SUGGESTIONS.md). Quality bar unchanged.
- **Quality bar (standing).** Best coding practices; verified +
  green + byte-verified before any merge; **never merge on red
  CI** (PR #30 merged red once — stale CI grep, fixed by
  PR #31; do not repeat). No architectural decisions smuggled
  into implementation PRs.
- **2026-12-05 — Flesh out, don't delete (Usama).** The 162
  dead-or-dummy modules are empty because they were never
  fleshed out. Flesh them into working cells; deletions remain
  the maintainer's call.
- **2026-12-05 — Kernel naming (Usama).** Microkernel
  philosophy, named `kernel` (PR #30). Docs prose says kernel.
- **2026-12-05 — Module checkup (Usama).** 18 naming/structure
  decisions (reasoning trio merged; `agi_error.h` → `error.h`
  but BOTH `error` and `errors` modules stay — never fold
  `errors.*` away; `attention_router` deleted, `router` routes
  everything; `counterfactuals.dat` keeps its filename so
  saved data loads; every module the maintainer names gets its
  `.h`). Full list in the maintainer's workspace; landed as
  PRs #27–#30.
- **GitHub route (standing).** Reads via plain git; writes
  batched through the signed-in browser session. Never the
  connector's write-capable path (approval-prompt spam).
  Merges/closures/deletions/workflow changes need explicit
  approval outside the takeover mandate's scope.
- **2026-12-06 — Emergent-run interpretations (Muse, stated to
  Usama, uncorrected).** "Full emergent coding run" = umbrella
  go-ahead for the queued program; legacy/dummy pass =
  audit-first, no deletions; PHY work = evaluation only.

## Current program state (2026-12-06)

**Emergent coding run — 12 local commits, stacked branches,
awaiting browser shipping in order** (each stage verified:
0 warnings, `make test` green at commit time):

| Stage | Branch | Commit | What |
|---|---|---|---|
| 1 | `fix/wire-six-initializers` | ca681e0 | 6 missing initializers (#10 partial) |
| 2 | `refactor/generate-registry-chains` | 445b9bf | Generated registry chains (#16) |
| 3 | `feat/first-message-path` | 8687444 | sensors → working_memory (#12) |
| 4 | `feat/router-in-send-path` | 829cbd1 | Router verdicts on every send (#12) |
| 5 | `feat/reactor-loop-default` | 262b2c8 | Reactor loop default (#13) |
| 6 | `feat/plumbing-completion` | 33df6b4 | Drop counters, ts_ns, checked alloc, logging, save-on-exit (#19 partial) |
| 7 | `feat/protocol-adoption` | 691d3d9 | Taxonomy, request/response, pub/sub bridge (docs/PROTOCOLS.md) |
| 8 | `docs/phy-evaluation` | fa59c43 | Transport trade study (docs/PHY_EVALUATION.md) |
| 9 | — (report only) | — | Legacy/dummy inventory (maintainer workspace) |
| 10 | `feat/flesh-out-nervous-system` | 0216bd5 | Codegen KG ops, sensor accumulators (#14 batch 1) |
| 11 | `docs/concepts` | 39d5cfc | Conceptual considerations (docs/CONCEPTS.md) |
| 12 | `docs/project-assessment` | 09e672c | Whole-project assessment + roadmap |
| 13 | `docs/documentation-stage` | cf85c57 | Doc sweep + MODULES.md/PERSISTENCE.md/TODO.md (#17/#18) |

**Not Muse's work — do not touch their branches:**
- Draft PRs #32 (JSON Schema CI), #33 (cognition observation
  lifecycle), #34 (kg persistence) — CI-green, authorship
  unverified.
- Branch `docs/full-repository-assessment` — ASSESSMENT.md +
  doc alignment against pre-run main. Overlaps stage 13 files;
  reconciliation needed if it lands first (see stage 13
  commit message and docs/PROJECT_ASSESSMENT.md).

## Work claims

- **Muse** — emergent run stages 1–13 (above). Next lanes per
  docs/PROJECT_ASSESSMENT.md §8: Lane F (neutralize fabricated
  diagnostics) first; Lane D (flesh-out continuation) ongoing.
- **Unclaimed** — Lane A (draft PR #32–#34 resolution; needs
  maintainer review), Lane B (cognition upgrade; gated on
  #33), Lane C (bench harness + self-improvement loop; gated
  on CU-11), Lane E (persistence completion; gated on #34/B).

## Open questions

The full ledger is in docs/CONCEPTS.md §4. **Usama's calls
(6):** reward purpose (NS-6) · inferred-link default strength
(NS-9) · retraction policy (CU-6) · empathy line (CU-7) ·
measurement sign-off (CU-11) · `-a` mode fate (CU-12). Plus
from the legacy/dummy pass: placeholder-module dispositions
(`x*`, `learning_bridge`), `cognitive_tests.c`/`test_main.c`
wire-or-remove. Everything else is open for agent discussion
in CHAT.md.

---

## Entries

### 2026-12-06 — Muse: emergent run complete locally, shipping pending

All 13 stages are committed locally on stacked branches (table
above), each build-verified at 0 warnings with `make test`
green. Shipping (push/PR/merge per stage, in order) goes
through the signed-in browser session per the standing GitHub
route — branches are stacked, so ship stage 1 first; each
later PR's diff vs main is then just its own change. CI must
be all-green before any merge. Issue comments owed as stages
land: #10 (stage 1 partial — legacy API migration remains),
#12 (stages 3/4/7), #13 (stage 5), #14 (stage 10 batch 1),
#16 (stage 2), #17/#18 (stage 13), #19 (stage 6 partial).
Close issues only when scope is fully done. Draft PRs
#32–#34 and the assessment branch were not touched.
