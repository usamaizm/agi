# Necessary-module program — flesh, wire, integrate

Base: agi main `749ea94` (#310), refreshed 2026-12-29 from the
original `b2fc198` (#283) deeming. Handler depth at the audit base
(unchanged by the #284–#300 merge run, which added no handlers):
269 handlers — 15 real/operational, 236 state/validate-only
(16 validate-only + 220 state-record/report-sync), 18 placeholder;
13 declared production routes; 21 adopted receive-only stock nodes.
In-repo sources: [KEYSTONE_MODULES.md](KEYSTONE_MODULES.md)
(32 keystone / 28 supporting / 66 candidate-merge /
143 candidate-remove; audit base `de99fec`, refreshed `9baadb5` —
re-audit owed), [KEYSTONE_PRUNE.md](KEYSTONE_PRUNE.md)
(alias slice 1 merged, no deletions), `../MODULE_MATURITY.md`
(18 supported / 232 experimental / 18 placeholder / 1 optional).
Since the deeming, memory consolidation (#284) and the world-model
prediction slice (#285) merged as substrates without production
callers; neither changes the necessary set.

Owner direction (2026-12-29): program all modules, fleshed out,
properly coded, wired up and integrated — **only the ones deemed
necessary**. This document is that deeming, with the tranche plan.
It authorizes no deletions: keystone deletions remain owner-gated,
candidate means "justify or retire", and both `error` and `errors`
stay. Knowledge writes stay PROPOSED-only; promotion machinery and
the consequences module stay unbuilt pending the free-being ruling.

## Decision: the necessary set

**64 of 269 registered modules are necessary** and get the full
flesh/wire/integrate treatment. The rest are conditional interfaces,
aliases, or justify-or-retire stock that stays fail-closed and
unfleshed until a named consumer appears.

| Tier | Count | Meaning |
|---|---:|---|
| 0 — substrate (non-registered) | — | The organs' connective tissue; already mostly real, needs callers |
| 1 — necessary core (keystone) | 32 | Removal breaks perception/cognition/knowledge/agency/safety/kernel |
| 2 — necessary supporting | 32 | Real callers/tests/routes, operational handlers, or owner/vision-mandated |
| 3 — conditional interface / alias | 78 | Honest unavailable nodes and canonical-alias names; no separate flesh |
| 4 — not necessary now | 127 | Justify-or-retire; keep fail-closed, do not flesh, deletion owner-gated |

64 + 78 + 127 = 269. Tier 3/4 split: candidate-merge 66 minus
`error`/`errors` (promoted to Tier 2 by owner direction) = 64 alias
names, plus 14 placeholder transport names not already in Tier 1/2
(`http`, `https`, `i2p`, `internet`, `ipv4`, `ipv6`, `network`,
`networks`, `p2p`, `server`, `sockets`, `tcp`, and `messenger`/`ipc`
as unbacked comms names) = 78. Tier 4 is the remaining
candidate-remove stock after promoting `messaging` and
`world_model` to Tier 2 and moving the 14 above to Tier 3:
143 − 2 − 14 = 127.

### Tier 0 — substrate (necessary, not in the 269)

`kernel`, `harness`, `module_registry`, `node_bus`, `bus`, `fabric`,
`action_gateway`, `planning`, `planning_executor`, `knowledge_base`,
`rsi_loop`, `rsi_exec`, `os_sandbox`, `state_manager`, `assembly`,
`platonic`, `spatial_map`, `interconnect`, `module_alias`, plus
staged substrates as they land (emergence-RSI, eval corpus,
parallel/collaboration runtime). These are where integration lives;
several still lack production callers, which is a wiring defect,
not a reason to add modules.

### Tier 1 — necessary core (32 keystone)

`calibration`, `cognition`, `consolidation`, `episodic_memory`,
`ethics`, `evaluator`, `event_bus`, `goal`, `hearing`, `identity`,
`io`, `knowledge`, `knowledge_graph`, `language`, `learning`,
`memory`, `metacognition`, `modules`, `morals`, `motor`, `reactor`,
`reasoning`, `router`, `safety`, `scheduler`, `semantic_memory`,
`sensors`, `tests`, `timer`, `vision`, `working_memory`, `x_macros`.

Handler reality inside Tier 1: only 10 are operational today
(`cognition`, `episodic_memory`, `event_bus`, `goal`, `io`,
`language`, `memory`, `safety`, `timer`, `working_memory`),
the adopted mind/kernel nodes are mostly validate-only, and
`hearing`/`vision`/`motor` are placeholder interfaces. Tier 1 is
necessary, not finished.

### Tier 2 — necessary supporting (32)

The 28 supporting modules — `accumulators`, `ai`, `attention`,
`autonomous`, `capabilities`, `clock`, `code_generation`,
`counter_factual`, `date`, `evolve`, `id`, `identification`, `ip`,
`link`, `localization`, `macro`, `migration`, `pipes`,
`programming`, `registry`, `self_improvement_proposal`, `sense`,
`socket`, `spatial`, `speech`, `test`, `theory_of_mind`,
`vocabulary` — plus four promotions with stated reasons:

- `messaging` — candidate-remove by symbol search, but one of only
  15 operational handlers (dispatches to registered destination);
  operational evidence outranks caller-count evidence.
- `world_model` — candidate-remove at audit base, but the
  self_map/self_model/world_model knowledge base is owner-directed
  vision; the predictor work (#285) builds on it.
- `error` + `errors` — owner direction: both stay, neither aliases
  the other; therefore both get real, distinct contracts.

`ip`, `socket`, `speech` are necessary **as interfaces**: honest
unavailable-with-reason until a provider/backend lands, never a
claimed stack or voice.

### Tier 3 — conditional (78): interface or alias, no separate flesh

- **Alias names (64):** the candidate-merge groups. Canonical
  sibling gets fleshed (if Tier 1/2) or stays stock; alias resolves
  through `module_alias` descriptors (17 already tabled), keeps its
  name discoverable, claims no TX ID, holds no independent state
  after fold. Judgment groups (affect, awareness, alert, time,
  learn/learning, test/tests, x-variants) each need a named
  canonical + state-fold plan before any fold; `learn` folds into
  `learning`, `test`/`tests` both Tier 1/2 so neither folds yet.
- **Transport/device interfaces (14):** unavailable-with-reason
  nodes. They become necessary-as-backend only when the
  authenticated Ethernet/UDP provider (transport) or a real device
  probe (perception/actuation) is the named consumer. Until then:
  probe and handler agree, unsupported returns explicit status,
  asserted detections/labels are never recorded as observations.

### Tier 4 — not necessary now (127)

Remaining candidate-remove stock: lexical/type/build vocabulary
(`int`, `struct`, `void`, `macro_definition`, …), duplicated
diagnostics, unbacked registries. Program for Tier 4 is explicitly
**not** fleshing: keep fail-closed handlers, keep tests green,
require a named consumer + acceptance test to promote any one of
them to Tier 2, otherwise retire to optional/legacy pack behind the
bridge when the owner rules on deletions. Fleshing Tier 4 is
complexity creep with better PR descriptions.

## Definition of done per necessary module

A Tier 1/2 module is "fleshed, wired, integrated" only when all
seven hold; anything less is labelled with the missing item:

1. **Real operation:** handler performs a domain operation
   (compute/decide/route/store through substantive API/publish),
   not report-sync overwrite. Reject leaves state untouched.
2. **Typed contract:** descriptor + typed RX/TX IDs, command/query
   payloads, reply frame with correlation where a reply is owed.
   `MSG_NOTIFY` report-sync retained only as consistency check.
3. **Production caller/route:** a declared route or CLI/harness
   caller actually sends the command; assembly bond upgraded from
   declared/seed to observed exchange. No caller = not integrated.
4. **Persistence where state matters:** durable save/load with
   digest, bounded load, fail-closed on corruption; in-memory-only
   stated plainly where that is the honest limit.
5. **Epistemic discipline:** knowledge-affecting writes enter
   PROPOSED only; reasoning reads ACCEPTED only; abstention counted,
   never dropped; no handler promotes.
6. **Tests:** focused test proves state effect or derived reply,
   reject-untouched, and boundary/finite validation; sanitizer
   clean; exact-head CI 8/8 before merge.
7. **Honest label:** maturity/contract record generated, not
   hand-maintained; placeholder/unavailable stated in `agi doctor`
   and docs; capability claim matches implementation.

## Tranche plan (ship order)

Tranches 1–3 are already staged/running as of 2026-12-29
(handler tranche 1 kernel commands staged; tranche 2 mind commands
running; sensors + placeholder-unavailable + stock descriptors/TX
staged/running). The plan below absorbs them and continues.

### T1 — Kernel command/query (Tier 1/2, validate-only first)

`router`, `scheduler`, `reactor`, `modules`, `x_macros`, `tests`,
`accumulators`. Typed commands invoke existing APIs
(route/submit/select/supervise/register/list/run/accumulate),
replies carry measured results. Acceptance: bus message changes
observable state or returns derived answer; report payload becomes
consistency check only. Then typed TX/descriptors for adopted 21
(generated descriptors, TX IDs, reply correlation) so these nodes
transmit, not only receive.

### T2 — Mind command/query (Tier 1, validate-only)

`knowledge_graph`, `knowledge`, `learning`, `learn` (alias path),
`metacognition`, `calibration`, `code_generation`, `migration`.
Teach/query/consult/record-outcome payloads. Knowledge writes
PROPOSED-only, query abstains honestly, calibration ingests scored
outcomes (not report comparison), codegen abstains on
PROPOSED-only support. Acceptance: bus teach → PROPOSED assertion →
query round-trip; no ACCEPTED fabrication; truth-hardening
(store-level PROPOSED forcing, no basis-free `set_status`→ACCEPTED,
status-aware legacy query) lands with or before this tranche.

### T3 — Perception/actuation interfaces (Tier 1/2 placeholder)

`sensors` handler actually samples registered sources through the
#283 conditioning pipeline on timer, publishes accepted readings /
counted rejects, stale/fault health observable. `vision`,
`hearing`, `motor`, `speech`: device probe + unavailable-with-
reason reporting in `agi doctor`; no asserted label recorded as
observation; backend only behind a real probe. Routes
vision/hearing→cognition, cognition→motor, sensors→working_memory/
cognition become observed exchange, not declared only.

### T4 — Memory family integration (Tier 1 state-only → operational)

`semantic_memory`, `consolidation`, `reasoning`, `evaluator`
(the 4 adopted state-only nodes) plus `memory`, `episodic_memory`,
`working_memory` reply/correlation completion. Consolidation
candidates PROPOSED-only with tombstones (shipping as #284);
semantic recall derives answers; reasoning consult over ACCEPTED
only with counted abstention; evaluator scores held-out cases
through the RSI executor wiring. Acceptance: each adopted node
has typed TX, a production caller, and an observed-exchange bond.

### T5 — Agency/values/identity (Tier 1 state-only)

`ethics`, `morals`, `identity`, `goal` (reply completion),
`safety` (policy query), `event_bus`/`io`/`timer`/`language`
(contract completion only — already operational). Ethics/morals
evaluate proposed actions against recorded rules and return a
derived verdict with basis, never overwrite-from-report; identity
answers self_map queries from measured wiring. No consequences
module, no promotion machinery — free-being gate intact.

### T6 — Supporting operational completion (Tier 2)

`attention`, `clock`, `localization`, `messaging`, `vocabulary`
(already operational: add descriptor/TX/caller/contract gate);
`ai`, `autonomous`, `capabilities`, `counter_factual`, `date`,
`evolve`, `id`, `identification`, `link`, `macro`, `pipes`,
`programming`, `registry`, `self_improvement_proposal`, `sense`,
`spatial`, `test`, `theory_of_mind`, `world_model`, `error`,
`errors` (state-only: convert to operations on the real substrate —
counterfactual evaluation, spatial queries over `spatial_map`,
world-model prediction scored once with Brier, error/errors distinct
typed error contracts, registry/capabilities answering discovery
queries). `ip`/`socket` stay unavailable-interface until T8.

### T7 — Handler contract gate (all tiers)

Machine-readable per-handler contract (command/query/report, reply
type, state effect, backend claim, tier) checked in CI against
`MODULE_MATURITY.md` and this tiering. Acceptance: no module can be
labelled operational/supported without a command/query test proving
state effect or derived reply; audit counts generated, not
hand-maintained; Tier 4 cannot silently acquire a backend claim.

### T8 — Transport backends (Tier 3 → Tier 2 on evidence)

Authenticated Ethernet/UDP provider first; then `tcp`/`socket`/
`server`/`http`/`https` only as real stacks over it, `ipv4`/`ipv6`/
`ip` as address handling with tests, `internet`/`network`/
`networks`/`p2p`/`i2p` last and only with a named consumer and
threat model. Each promotion Tier 3→2 requires backend + handler +
tests in the same change that removes the unavailable entry.

### T9 — Alias folds + Tier 4 disposition (owner-gated endgame)

Fold alias groups one at a time (canonical adopted first, alias
descriptor replaces stock registration, count drops measurably,
state-fold/migration specified, old name resolves). Tier 4:
named consumer or retire to optional/legacy pack. **No deletion in
this program without the owner's keystone ruling**; T9 prepares
evidence and alias safety, it does not execute retirements.

## Report-sync conversion order

220 state-record/report-sync handlers convert in this order —
necessary first, by blast radius, never Tier 4 before Tier 1/2:

1. **Validate-only 16** (sharpest: real API exists, handler proves
   report matches state): kernel 7 (T1) → mind 8 (T2) → `sensors`
   (T3). Conversion = command/query payload invoking the API;
   report payload demoted to consistency check, then removed when
   no producer needs it.
2. **Adopted state-only 4:** `reasoning`, `semantic_memory`,
   `consolidation`, `evaluator` (T4) — they sit on the bus already;
   receive-only report-sync on adopted nodes is the worst ratio of
   claim to capability in the repo.
3. **Tier 1 state-only remainder:** `ethics`, `identity`, `morals`
   (T5), plus contract completion for operational Tier 1.
4. **Tier 2 state-only:** agency/interface first (`autonomous`,
   `capabilities`, `registry`, `self_improvement_proposal`,
   `theory_of_mind`, `world_model`), then evolution/integrity
   (`evolve`, `counter_factual`, `error`, `errors`), then
   source/programming (`programming`, `macro`, `test`), then
   identity/time/space (`id`, `identification`, `date`, `spatial`,
   `link`, `pipes`, `sense`, `ai`) (T6).
5. **Tier 3 alias canonicals** that are state-only (e.g. `compile`,
   `container`, `contract`, `emotion` group canonical, `snapshot`,
   `symbol`, `token`, `type`): convert only the canonical, only
   when a Tier 1/2 consumer names it (sandboxed compile/test for
   RSI/codegen is the first such consumer); aliases never convert.
6. **Tier 4:** no conversion. Report-sync fail-closed is the
   correct terminal state until promotion evidence or retirement.

Within every step: one cluster per PR, tests → root → docs →
build_support → Makefile last, refresh shared files if main moves,
exact-head 8/8 green or no merge, merged-vs-staged reported
separately. Parallel lanes run ahead staging the next cluster while
CI gates the current merge; CI never gates preparation.

## What this program deliberately does not do

- No module deletions, no alias retirement execution (owner ruling).
- No D3 promotion machinery, no consequences module, no owner
  `accept:` step (free-being ruling).
- No claimed backends: network/device/speech/vision/hearing/motor
  stay unavailable-with-reason until probed real.
- No fleshing Tier 4 to hit a count; 269 is a snapshot, not a
  target, and the necessary 64 is a working set, not a new constant
  — promotion/demotion happens on consumer evidence, recorded here.
- No generalization, emergence, or RSI shipped-code claims from
  synthetic fixtures; gates dispose, emergence proposes.

## Success measure

Not module count. The program is done when: every Tier 1/2 module
meets the seven-point definition above; adopted nodes transmit
typed frames on observed routes; report-sync survives only in
Tier 3 aliases/Tier 4 stock; the contract gate generates the audit;
and a random agent landing on the repo can see, per module, what is
real, what is unavailable, and what is claimable — in ten minutes.
