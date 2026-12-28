# Self-assembly dynamics

Status: implemented and unit-tested (`assembly.c/.h`,
`tests/test_assembly.c`) with a production caller in the harness
(lane AG). Infrastructure beside `node_bus`, not a registered
stock module.

## Production caller

At `harness_connect()` the harness feeds the store from real
declared structure: nodes are the declared-route endpoints plus
adopted stock nodes, adopted stock modules (kernel-adjacent and
mind keystone tiers, stock-registration slices 1-2) are seeds, and each declared route proposes one bond on DESCRIPTOR
evidence. Seed-touching bonds also receive SEED corroboration and
reach STABLE; all other bonds stay PROVISIONAL, with no authority,
until a second independent class corroborates them. Observed
io-to-cognition exchange outcomes are recorded as EXCHANGE
evidence (success) or failure weakening. `harness_assembly_stats()`,
`harness_assembly_bond_authoritative()`, and
`harness_assembly_record_exchange()` expose the store; the harness
state carries measured node/bond/stable counts and yield. Route
learning consuming STABLE bonds only remains a later slice.

## Model

Components form weak, reversible bonds, following the algorithmic
core of self-assembly research: cooperative attachment,
proofreading, and annealing transplanted to module structure. No
claim of biological or materials fidelity.

- **Provisional bonds carry no authority.** A bond forms at low
  strength on one affinity signal (descriptor TX/RX complementarity
  or capability complement). Nothing downstream may treat it as
  structure; `assembly_bond_authoritative()` is true only for
  STABLE bonds.
- **Cooperative threshold tau=2.** A bond becomes STABLE only with
  at least two independent corroboration classes (descriptor,
  capability, observed successful exchange, keystone-seed
  adjacency). Repeating one class never counts twice, so no single
  signal can stabilize a bond — the kinetic-trap defence: a wrong
  node with a plausible descriptor never stabilizes without
  independent evidence, and failure evidence dissolves it quickly.
- **Strengthen on local match.** New corroboration classes and
  successful exchanges raise bounded milli-strength (0..1000) with
  diminishing returns; failures lower it.
- **Reverse pathway with hysteresis.** Provisional bonds dissolve
  fast under failure. STABLE bonds weaken first (WEAKENING, losing
  authority) and dissolve only at low strength under sustained
  failure, so structure does not oscillate. Every dissolution is
  recorded with its reason (failure or stale); dissolution is
  normal operation, not an error.
- **Annealing.** `assembly_anneal()` weakens bonds whose evidence
  is stale; stale structure must re-earn stability. Keystone seed
  bonds anneal at half rate, never exempt.
- **Seeding.** Seed (keystone) adjacency gives a formation-strength
  bonus and can serve as one corroboration class, but a seed claim
  with no seed endpoint is rejected, and seed adjacency alone
  never stabilizes a bond.
- **Yield.** `assembly_stats()` reports counts by state,
  dissolutions by reason, and yield: STABLE bonds with failure
  rate at most 10%, per mille of all bonds ever formed. Exact
  integer arithmetic, no fabricated score.

## Fail-closed

Unknown node, duplicate node or bond (either name order),
self-bond, invalid or unsubstantiated evidence class, exchange or
seed evidence trying to conjure a bond from nothing, capacity
overflow, and tick regression are all rejected with state
untouched.

## Limits and sequencing

- Affinity signals are caller-asserted classes; the module checks
  independence and seed substantiation, not the truth of a
  descriptor claim. Real binding energy is observed outcomes.
- Slice 2 (done, lane AG): harness feeds descriptor and exchange
  evidence and reports measured counts/yield. Route learning
  consuming STABLE bonds only is still later.
- Slice 3: RSI integration — proposals as tiles, cooperative
  corroboration for promotion, dissolution as rollback.
- Assembly governs module structure only. Knowledge promotion
  (PROPOSED to ACCEPTED) is not decided here.
