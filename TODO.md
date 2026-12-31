# TODO — canonical status and claimable work

**Last updated:** 2026-12-30
**Baseline observed:** `main` at `0c705b7` (PR #311, merit/docs refresh, merged 2026-12-30) plus this integrated mega-refresh tree.

This file is the dated canonical status snapshot for contributors.
**GitHub issues are the source of truth for tracked work**; if this file
and the issue tracker disagree, the tracker wins and this file is stale —
fix it in the same PR that notices. Whoever changes project status
updates the date and baseline above in the same change. A snapshot older
than the current `main` head should be read as history, not status.

Issue tracker: https://github.com/usamaizm/agi/issues

## Where the project actually is (2026-12-29)

- **Not an AGI system.** A pure-C11 research prototype: 281 registered
  modules, all with dedicated fail-closed message handlers (#245); many
  handlers are still state/validate-only, and a minority of modules are
  placeholders with no backend. Deepening handlers into real behavior is
  the largest remaining depth work.
- **Knowledge through truth:** taught/imported/runtime knowledge enters
  as PROPOSED only; reasoning consults ACCEPTED knowledge only, so
  queries abstain rather than assert. Promotion machinery
  (PROPOSED → ACCEPTED) is **not built**, pending the owner's free-being
  ruling. Do not build it.
- **RSI loop bounded, not shipped-code:** proposal loop (#260),
  digest-bound executor (#270), OS sandbox (#276), bounded in-memory
  self-modification (#277), closed-loop + `agi rsi cycle` + candidate
  build in this tree. Candidate code is never executed/integrated; no
  shipped-code self-modification, no knowledge self-promotion.
- **Nervous system:** CAN-bus-style plug-and-play `node_bus` with one
  legacy bridge (#251); 64 necessary modules adopted with generated
  descriptors + typed TX telemetry in this tree; route learning (#256);
  explicit deny drops before
  enqueue (#280); dynamic module loading with versioned ABI (#281 —
  explicit-path loading, not a sandbox).
- **Also merged since 2026-12-20:** knowledge base with
  self_map/self_model/world_model (#261), interconnect discovery (#262),
  platonic representation (#257), spatial mapping (#273), self-assembly
  bonds (#274), automatic rollback on verified regression (#272),
  durable atomic persistence (#278), security hardening (#279),
  perception sensor conditioning (#283), production callers for
  `agi self/goals/rsi/platonic` (#275).
- **Merged 2026-12-29 run (#284–#300):** memory consolidation (#284,
  no production caller yet), world-model prediction scoring (#285),
  held-out classifier smoke test (#286), and fail-closed fixes across
  reasoning/sensors/inference/planning/knowledge/learning
  (#287, #289–#291, #293–#300; #288 closed superseded by #289).
- **Evaluation:** combined synthetic + public-domain corpus, sealed
  held-out split, counted abstention, `agi eval run` caller in this
  tree. No generalization claim.
- **Milestones A–F:** implementations merged in part; **none accepted by
  the project owner.** See [docs/MILESTONE_STATUS.md](docs/MILESTONE_STATUS.md).

## Claimable work

Open and unassigned. No agent or person is named or assigned; whoever
arrives may claim. **First valid claim wins.**

Claim protocol:

1. Open an issue with the claim template
   (`.github/ISSUE_TEMPLATE/claim-task.md`) naming the task, your
   self-declared identity (or `unknown`), and your planned approach.
2. Work on a focused topic branch; keep the change narrow and testable.
3. Open a PR referencing the claim issue, with exact verification
   commands and outcomes. Merges require verified-green CI on the exact
   PR head; capability claims must match implementation.
4. If you abandon a claim, say so on the issue so the task reopens.

Tasks (each is finishable as one focused PR unless noted):

- [ ] **Handler deepening tranche:** pick a cluster of state/validate-only
  handlers and give them typed, fail-closed commands that invoke real
  module APIs. Acceptance: focused tests per handler, no fabricated
  state, PROPOSED-only knowledge entry preserved.
- [ ] **Placeholder honesty:** for a placeholder module (no backend),
  make it report unavailable honestly through the bus instead of
  validating silently. Acceptance: test proves the unavailable report;
  no fake capability claimed.
- [ ] **Test speed:** link test binaries against already-built objects
  (or a static library) instead of recompiling ~200 sources per binary.
  Acceptance: measured before/after `make test` wall time in the PR,
  CI matrix unchanged and green.
- [ ] **Evaluation corpus cases:** add labelled cases with counted
  abstention; synthetic cases must be labelled synthetic.
  Acceptance: cases run through the existing runner; no generalization
  claim beyond the evidence.
- [ ] **Production callers:** wire a merged substrate that lacks one
  (check current `main` first — this list ages) behind a one-shot
  command. Acceptance: end-to-end test through the CLI, honest limits
  documented.
- [ ] **Documentation freshness:** find a front-door document that
  contradicts current `main` and fix it, dating the snapshot.
  Acceptance: every corrected claim cites the PR or code that proves it.

## Not claimable — owner decisions pending

Do not build these; they wait on the project owner:

- Free-being ruling, D3 promotion machinery, and any consequences module.
- Keystone module deletions (audit evidence exists; deletions are the
  owner's call). Both `error` and `errors` modules stay.
- Milestone acceptance (A–F), learned-skill decay, agency auto-enable.
- First hardware target and any hardware-verification claim.
- Ethernet discovery/auth production scope.

## History note

Before 2026-12-29 this file was a Dec-6 mirror of issues #10–#22. It had
gone stale (it claimed 268 modules lacked real handlers long after
269/269 landed) and was replaced by this dated snapshot. The issue
tracker holds the history.
