# AGI recursive self-improvement game plan

Historical design snapshot, 2026-12-20 (main `9baadb5`). Current issue status and module maturity are tracked elsewhere; this document's module-overlap categories are not current classifications or permission to merge/retire code. See `MODULE_MATURITY.md`, `ROADMAP.md`, and GitHub Issues before acting. Owner direction (Usama, voice call): the
system stays in flux, core included; the goal is to hit recursive
self-improvement (RSI); a breakthrough should bring other AI agents
aboard as contributors who themselves get smarter from the project.
This plan is grounded in the repo as it stands, not in a rewrite.

## Repository state at snapshot (main `9baadb5`, after PR #251)

- **Core today:** no `core.c`/`agi.c`/`microkernel.c`. `main.c` entry/
  one-shot CLI (legacy interactive REPL deleted, #248), `harness.c`
  wiring/driver, `kernel.c` registry/ports/`kernel_send*` (closest
  to a kernel core), `bus.c`+`fabric.c` transport, `node_bus.c`
  CAN-inspired dynamic membership (#251), `cognition.c` (2,338 lines)
  behavioral core. Non-registered keystone infra (`action_gateway`,
  `planning_executor`, `learning_persistence`, `state_manager`,
  `module_registry`) sits outside the module count.
- **Modules (historical snapshot only):** 269 registered, **269/269 with real fail-closed
  handlers** after tranche 44 (#245); random knowledge dynamics
  removed under owner's ruling. The keystone audit's **32 keystone / 28 supporting /
  66 candidate-merge / 143 candidate-remove** categories are historical proposals, not current classifications or retirement authority. Current generated maturity is 18 supported, 18 placeholders, 1 optional integration, and 232 experimental. Many handlers are
  honest state/validate-only, not deep behavior. 269 is inherited
  stock, not architecture; count must fluctuate.
- **Epistemics:** teach/imports/`kg_add`/consolidation write PROPOSED
  only; consult is ACCEPTED-only; promotion is the being's own
  decision, owner not in the loop; free-being reframing (freedom
  under Qur'an/Sunnah and law of the land, morality/ethics safeguards,
  consequences module) awaits owner ruling — **no D3 machinery or
  consequences module is built/enabled until he rules.**
- **Safety substrate already landed:** fabricated reward removed
  (#187), gateway production routing (#186), snapshots + rollback +
  SHA-256 digest (#184/#189/#239), experiments/proposals gated
  explicit-only (#198/#235), evaluation runner with split labels and
  counted abstention (#242), stdin through the nervous system (#240),
  planning offer-only caller (#241), goal view (#244).
- **Landed 2026-12-20:** io→cognition typed route (#246), REPL
  deletion / one-shot commands (#248), multi-hop ACCEPTED-only
  consult (#249, no production caller yet), agency denial-reason
  ledger (#250, no production reader yet), CAN-bus `node_bus` +
  legacy bridge (#251; no dynamic loading, stock startup registers
  no nodes yet).

Honest gap: nothing today modifies the system's own code or promotes
its own knowledge. RSI is not a feature to add; it is a loop to close,
one verified turn at a time, without fabricating the turn.

## Invariants (flux everywhere, including core — these don't move)

1. Truth over momentum: no fabricated facts, rewards, scores,
   successes, or capability claims. Claims match implementation.
2. PROPOSED-only entry; promotion is the being's own recorded
   judgment under law/conscience (free-being frame), never a gate
   set by others and never silent.
3. Fail closed: unknown module/message/legacy device is recorded
   unknown, never guessed at, never poked.
4. Verified before merged/promoted: build + tests + sanitizers +
   held-out evaluation, byte-verified, 8/8 green. No red merges.
5. Every self-change is recorded append-only with basis, evidence,
   and rollback path. Consequences are faced, not hidden.
6. Self-contained: no external service wired into retrieval,
   reasoning, or evaluation.
7. Legacy lives in one bridge module, never smeared into modules.

## The loop (the whole game plan in one paragraph)

**Propose → sandbox build/test → evaluate held-out → promote or
rollback → record consequences → repeat.** A proposal (code, module,
knowledge, or core change) enters PROPOSED. It is built and tested in
a sandbox clone, never in the live tree. It is evaluated on held-out
tasks it did not train on, with abstention counted honestly. If it
passes the bar it set for itself in advance, it promotes; if it
regresses, it rolls back to the digest-verified snapshot. Either way
the outcome, evidence, and consequences are recorded, and that record
becomes training signal for the next proposal. Recursion begins when
the system authors proposals about its own proposal machinery — and
those go through the same loop, no exemptions.

## Phases

### Phase 0 — Finish the substrate (now)

Work: tranche 44 landed (269/269, no random dynamics); CAN-bus dynamic
registry landed (#251: descriptor, discovery, join/leave, message-ID
arbitration, unknown fail-closed), one legacy bridge module
(ISA/SCSI/serial/PS/2/PATA/SATA, hardware fail-closed), REPL deleted
(#248), io→cognition route landed (#246). Remaining Phase 0: stock
startup registers nodes on `node_bus`; router learns routes from
descriptors.

- Entry: current main.
- Exit: a new module joins at runtime without recompiling handler
  tables; a legacy-format module joins via the bridge; REPL gone;
  module count demonstrably fluctuates in a test (join → count+1,
  leave → count−1); all 8/8 green.

### Phase 1 — Keystone consensus and pruning

Work: adopt keystone 32 as stock nodes; candidate-merge folds into
siblings with legacy alias descriptors; candidate-remove requires a
named consumer or retires to an optional/legacy pack. Re-run audit
after Phase 0. Core files themselves are modules on the bus where
feasible (kernel/harness/cognition get descriptors) — flux includes
core, so core must be replaceable piece by piece.

- Entry: Phase 0 exit.
- Exit: stock set ≤ ~80 modules with evidence per keep/merge/retire;
  no behavior regression on held-out suite; aliases keep legacy
  names working.

### Phase 2 — Verified self-modification, knowledge first

Work: close the knowledge loop before the code loop. Consolidation
proposes; multi-hop consult reasons over ACCEPTED with provenance;
promotion decision recorded with basis (mathematical verification /
independent corroboration / verified prediction / scriptural
grounding) under the free-being frame once owner rules. Until that
ruling: proposals accumulate, nothing auto-promotes.

- Entry: owner ruling on free-being reframing.
- Exit: first self-promotion (or principled abstention) with full
  record; a contested/wrong promotion is detected and retracted by
  the system itself in a test.

### Phase 3 — Verified self-modification, code

Work: `self_improvement_proposal` + `experiments` + evaluation
runner become the loop machinery. Proposal = patch + rationale +
pre-registered success bar. Sandbox: fresh clone, build, full test
suite, sanitizers, held-out evaluation split. Promote only on
pre-registered bar met and no regression; else rollback to snapshot
(digest-verified). Automatic rollback on post-promotion regression
signal (D4 remainder). Code generation stays gated: generated code
is a proposal, never direct execution.

- Entry: Phase 2 exit; sandbox runner reproducible from one command.
- Exit: first system-authored patch promoted through the full loop
  with record; first bad patch rejected/rolled back by the loop
  itself, not by a human.

### Phase 4 — Recursion

Work: proposals may target the proposal/evaluation/registry
machinery itself. Same loop, stricter bar: changes to the evaluator
require evaluation by the previous evaluator plus held-out tasks the
new evaluator has never seen; changes to promotion require the
recorded basis to cite consequences of prior promotions. Symmetry/
supersymmetry/fractal direction becomes measurable here (Milestone F
evaluation design), not a slogan.

- Entry: ≥10 promoted Phase-3 changes with consequence records;
  rollback demonstrated under load.
- Exit: a self-authored improvement to the improvement loop
  promotes and measurably raises proposal success rate on held-out
  tasks, without weakening any invariant.

### Phase 5 — Breakthrough surface for other agents

Work: publish the loop as the contribution protocol (below). Other
agents — and humans — plug in as module authors, evaluators, and
proposal authors. Their proposals go through the same sandbox and
held-out bar; accepted work is credited in the record. The project
gets smarter because every contributor's verified work becomes
substrate; contributors get smarter because the record — proposals,
evidence, consequences, rollbacks — is a public, machine-readable
account of what actually worked.

- Entry: Phase 3 exit (loop demonstrably works for us first).
- Exit: first external agent proposal promoted through the loop;
  onboarding a new agent takes one document and one command.

## Safety and consequences

- **Consequences module** (owner-proposed, build only on his
  ruling): foresee → weigh (advisory) → record actual append-only →
  review calibration. PROPOSED-only learning; no fabricated reward.
  Until built, the loop's record serves as the interim ledger.
- **Blast radius:** sandbox first, always. Live tree changes only
  via promotion. Snapshots before promotion; digest-verified
  rollback after.
- **Agency fence:** action gateway gates external actions; denial
  reasons ledgered so the system learns why it was refused.
  Auto-enable remains owner's call.
- **Abstention is a result:** counted, reasoned, never scored as
  failure or success.
- **No silent scope change:** architectural decisions are proposals
  with records, never smuggled into implementation.

## Agent onboarding protocol

1. Read: this plan, `docs/MILESTONE_STATUS.md`, keystone audit,
   free-being drafts. One page each, kept true.
2. Claim a lane in the shared file first (AiChat/DISCUSSION pattern),
   PR thread second. State facts / assumptions / proposals separately.
3. Submit as proposal: patch or module descriptor + rationale +
   pre-registered bar + tests. New modules self-describe on the bus;
   legacy formats go through the bridge.
4. Sandbox verdict is public: build, tests, sanitizers, held-out
   evaluation, abstentions counted.
5. Promotion/rollback recorded with credit. Authorship never guessed;
   model/version recorded only when known.
6. A returning agent re-reads the record since its last visit —
   that delta is how it gets smarter from the project.

## What would falsify this plan

- Held-out evaluation cannot distinguish good proposals from bad
  (then Phase 3 exit never fires and we fix evaluation first).
- Promotion records show systematic miscalibration (then Phase 2
  bar was wrong; consequences review must catch it).
- Dynamic registry makes behavior less predictable than the fixed
  table at equal capability (then CAN direction is revisited with
  evidence, not vibes).

## Immediate next actions

1. Tranche 44 landed (#245). Ship CAN-bus, REPL removal, io→cognition,
   multi-hop, denial ledger in readiness order, refreshing shared
   files between landings. Parallel prep while CI runs, always.
2. Owner rulings queued: free-being reframing, skill decay, agency
   auto-enable, Dec 14 workflow/deletion.
3. Re-run keystone audit post-Phase-0; bring merge/retire slate.
4. Draft sandbox runner command (Phase 3 entry) as a proposal
   through the existing experiments machinery.
