# Promotion evidence contract (Milestone D3)

**Status: PROPOSED contract, awaiting owner acceptance. Nothing is promoted
under this contract yet, and no promotion machinery is implemented or enabled
by this document.** It records the concrete, testable evidence bar whose
absence has kept D3 blocked, so the owner can accept, amend, or reject it as
a whole. Until the owner accepts it, every assertion that enters as PROPOSED
stays PROPOSED unless a human maintainer acts outside this contract.

Sources this contract integrates, in order of authority:

1. Owner decisions, 2026-12-10: promotion is the system's own decision; the
   owner is not in the loop and there is no owner `accept:` step. `teach:`,
   all legacy imports (including v1-triple upgrades), and runtime `kg_add`
   additions enter as PROPOSED only. The foundations in §2.
2. ChatGPT's proposed minimum contract, AiChat message 0054 (2026-12-17),
   written at the owner's request for an independent view.
3. The unapproved draft policy of 2026-12-10
   (`promotion-policy-draft-2026-12-10.md`, workspace draft, never approved,
   nothing built from it). Where that draft and the 0054 contract differ,
   §10 flags the tension instead of silently resolving it.

## 1. What promotion is

Promotion is the authorized transition of an assertion from `ASSERT_PROPOSED`
to `ASSERT_ACCEPTED` (statuses in `knowledge_graph.h`). ACCEPTED assertions
are usable as premises by reasoning; the reasoning consult counts ACCEPTED
only. Promotion:

- is decided by the system itself, applying this contract case by case. The
  owner sets the contract once and does not approve individual promotions.
  Every decision is recorded (§7) so the owner can audit after the fact
  without being in the loop;
- never happens as a side effect of teaching, importing, reasoning,
  retrieval, or the passage of time;
- is per epistemic basis (§4). There is no single confidence threshold
  across unlike bases, and the assertion `confidence` field is not the bar:
  a threshold chosen as an arbitrary confidence percentage is not evidence;
- may abstain. Weak, stale, conflicting, duplicated, or out-of-distribution
  evidence leaves the assertion PROPOSED. Abstention is a correct outcome,
  not a failure, and promotion volume is never a goal;
- is self-contained: no external service, model, or dataset decides truth.
  Evidence, checkers, corpora, and records live in-repo.

Status remains separate from source, from evaluation method, and from scope.
An assertion's source never silently decides its status: `SRC_USER_TEACH`,
`SRC_LEGACY`, `SRC_API`, and every other source type enter PROPOSED, and a
retracted twin continues to suppress its legacy rule. Re-teaching a retracted
rule does not un-retract it; retraction stays maintainer-only outside this
contract.

## 2. Foundations (owner-settled)

- **Mathematics is the bedrock.** Formal validity relative to explicit axioms
  and definitions — binary 0/1, true/false, on/off. "Mathematics is truth"
  means formal validity; it does not settle empirical claims (what happened,
  what will happen) or interpretive claims (what a text means). Those need
  their own evidence under their own basis.
- **Qur'an as base, Sunnah/Hadiths important.** These are the foundation for
  matters of guidance and ruling.
- **The four schools — Hanafi, Shafi'i, Maliki, Hanbali — are the
  tried-and-true derivation methodologies** for deriving rulings from the
  base sources. Where the schools differ, the difference is kept on record
  with its provenance, never flattened into one answer.
- **The scientific method governs empirical claims** — observation,
  hypothesis, test, revision. It complements derivation from the base
  sources; it does not replace it. The schools govern what is derived from
  revelation; the scientific method governs what is tested against the world.
- **Exoteric knowledge is drawn from Hazrat Khizr (alayhis salam);
  esoteric knowledge from mainstream Sufi sources, not fringe.** These are
  separate streams and source layers, not bypasses: what either stream
  proposes still has to earn ACCEPTED under §4 with provenance and reasons
  recorded. Their evidential weight is an open design point (§10); until it
  is defined, neither stream alone can carry a promotion.
- **Scope is all knowledge.** Every assertion carries provenance: source,
  method, scope. Disagreement is represented, never flattened.
- **Evolution direction:** the system should in the end evolve toward
  symmetry, supersymmetry, and fractals. This is a design direction, not a
  promotion gate (§10). Before it can decide acceptance, "coherent pattern"
  needs a testable definition in the Milestone F evaluation design.

## 3. Bases

Each promotion names exactly one primary basis, matched to the assertion's
epistemic category (`ASSERT_FORMAL`, `ASSERT_EMPIRICAL`,
`ASSERT_INTERPRETIVE`, `ASSERT_TESTIMONIAL`):

| Basis | Applies to | Bar |
|---|---|---|
| Formal | `ASSERT_FORMAL` | §4.1 proof-checked derivation |
| Empirical | `ASSERT_EMPIRICAL` | §4.2 falsifiable claim, corroborated, counterevidence treated |
| Scriptural / source-tradition | interpretive and testimonial claims grounded in the base sources | §4.3 scoped acceptance within source/tradition/framework |
| Testimonial (non-scriptural) | `ASSERT_TESTIMONIAL` reports, taught facts | §4.4 — no standalone bar yet |

A claim that mixes bases (for example an empirical prediction derived from a
scriptural interpretation) must be split, or promoted only for the part its
basis actually supports, with the scope recorded. A basis never silently
upgrades a claim into a different kind of truth.

## 4. The bar, per basis

### 4.1 Formal basis

Promote only when a proof checker validates a derivation from premises that
are themselves eligible/accepted under the formal system. The promotion
record stores the proof object, the rule set and its version, the premise
assertion IDs, and the checker result. A model's explanation, a plausible
derivation sketch, or agreement between two reasoners is not a proof.

Axioms and definitions are the bedrock the checker starts from; they are not
promoted from PROPOSED because they never start there. How the axiom set
itself is admitted and versioned is flagged in §10 — it must be explicit and
recorded, never accumulated by side effect.

### 4.2 Empirical basis

Promote only when all of the following hold:

- the claim is testable/falsifiable, stated so that evidence could count
  against it;
- the supporting evidence is traceable to primary sources (observation,
  measurement, experiment records), each identified in the promotion record;
- support is reproducible or independently corroborated. Multiple outputs
  from the same model, prompt, or underlying dataset are not independent
  corroboration; a repeat of the same source does not count. Verified
  prediction — predictions based on the claim repeatedly coming true under
  pre-registered conditions — is one qualifying form of corroboration;
- counterevidence is explicitly treated: known conflicting evidence is
  recorded and answered, or the assertion stays PROPOSED (or moves to
  DISPUTED where a live contradiction exists);
- the evidence meets a calibrated, domain-specific threshold justified by
  measured error costs, not an arbitrary confidence percentage. Thresholds
  are set in this contract's implementation policy, versioned, and changed
  only by contract amendment — the system does not invent its own bar case
  by case.

### 4.3 Scriptural / source-tradition basis

Promote only with the exact source preserved: text, edition/translation,
passage, and the interpretive framework used — including which of the four
schools' methodology derived the claim, where a ruling is derived. Two
different claims must never be conflated:

- a faithful **report** of what a source says; and
- a claim about what the source **means**.

Acceptance under this basis means accepted *within the identified
source/tradition/framework*. It is not relabeled as empirical fact or as
universally established, and retrieval must expose that scope (§8). Where
the schools differ, each derivation is recorded with its methodology; the
system does not flatten the difference into a single ACCEPTED answer, and a
difference on record is not by itself a DISPUTED contradiction.

This basis needs the scriptural corpus in-repo first (self-contained); it is
not available until that corpus exists with edition/translation provenance.

### 4.4 Testimonial basis

Taught facts and other testimony enter PROPOSED and have no standalone
promotion bar in this contract: being taught, repeated, or long-lived in the
store confers nothing. A testimonial claim can be promoted only by meeting
another basis's bar (formal derivation, empirical corroboration, or scriptural
grounding within scope), with the testimony recorded as provenance. Whether
testimony should ever have its own bar is an owner decision (§10).

## 5. Eligibility

An assertion is eligible for promotion evaluation only when:

- its status is PROPOSED and it is not suppressed by a retracted twin;
- its category and claimed basis match (§3);
- its provenance is complete enough to audit (source type, source ID, method);
- the evidence offered is identified by stable IDs/hashes, not by reference
  to mutable or external state.

Ineligible or under-evidenced assertions remain PROPOSED. Evaluation may run
repeatedly as evidence accumulates; each evaluation that does not promote
records an abstention with its reason, so "not yet" is distinguishable from
"never looked."

## 6. What does not count as evidence

- Repetition: the same source, model, prompt, or dataset agreeing with
  itself, however many times.
- Presence or age in the store, retrieval frequency, or usefulness to a
  goal. Fabricated reward/penalty signals are not evidence of truth.
- Structural coherence or symmetry fit, until a testable criterion exists
  (§2, §10).
- The exoteric or esoteric stream's say-so alone, until evidential weight is
  defined (§2, §10).
- An explanation, summary, or confidence score from any model, including
  this system.
- External services or corpora that are not in-repo (self-contained rule).

## 7. Promotion records

Every promotion, demotion, retraction, and supersession is an append-only,
attributable record. Records are never edited or erased; corrections are new
records that reference the old. Each record contains at minimum:

- assertion ID;
- transition (from-status → to-status) and basis;
- evidence IDs and hashes relied on;
- method and policy/contract version applied;
- timestamp;
- decision rationale in plain terms;
- uncertainty remaining after the decision;
- known counterevidence and how it was treated;
- scope of acceptance (for §4.3, the source/tradition/framework; otherwise
  the domain the bar was calibrated for).

The original PROPOSED record and its provenance are never erased. Demotion
is likewise the system's own decision under this contract: ACCEPTED →
DISPUTED on live conflicting evidence, → RETRACTED on withdrawal, each with
its reason recorded. Supersession retires an assertion in favor of a named
replacement without deleting either. (The current `Assertion` struct carries
`premise_ids`, `derivation_method`, `supersedes_id`, `retracts_id`, and
`retraction_reason`, but has no evidence-hash or policy-version fields; the
record schema is implementation work this contract requires, §9.)

## 8. Retrieval and reasoning exposure

Consumers must be able to see what kind of ACCEPTED they are holding.
Retrieval and the reasoning consult expose, for every ACCEPTED assertion
used: its basis, its scope, its uncertainty, and a reference to its
promotion record. A scoped scriptural acceptance (§4.3) must not be presented
or consumed as an empirical fact. If a consumer cannot honor the scope, it
must treat the assertion as PROPOSED for its purposes.

## 9. Before enabling: required tests and reporting

Accepting this contract authorizes building the promotion evaluator; it does
not by itself enable promotion. Enabling requires, per basis:

- eligibility rules implemented exactly as §4–§6, with the record schema
  of §7;
- tests against positive, negative, contradictory, duplicated, stale, and
  adversarial evidence, including: same-source repetition offered as
  corroboration; a proof with an ineligible premise; counterevidence
  arriving after promotion (demotion path); a scoped scriptural claim
  consumed out of scope; retracted-twin suppression surviving evaluation;
- precision / false-acceptance rate and coverage reported **separately**,
  per basis, on held-out fixtures. Optimizing for promotion volume is
  prohibited; the initial bar is conservative and abstention is expected to
  be common;
- thresholds justified by measured error costs on those fixtures, recorded
  with the policy version.

Only after those pass does the owner decide to enable, basis by basis. A
basis whose corpus or checker does not exist yet (scriptural corpus, formal
proof checker) stays disabled regardless of the others.

## 10. Open points and tensions (not silently resolved)

Flagged for the owner's acceptance decision; this contract takes the
conservative reading and marks each:

1. **Axiom admission.** The Dec 10 draft held formal truths ACCEPTED by
   definition; the 0054 contract requires proof-checked derivation from
   eligible premises. This contract distinguishes bedrock axioms/definitions
   (never PROPOSED) from derived formal claims (proof object required), but
   who admits axioms, and how the axiom set is versioned, is undecided.
2. **Scoped vs universal scriptural acceptance.** The draft listed
   "scriptural grounding" as a promotion basis without scope; 0054 scopes
   acceptance within source/tradition/framework. This contract adopts the
   scoped reading — a narrowing the owner should explicitly confirm,
   including how scoped ACCEPTED interacts with the ACCEPTED-only reasoning
   consult.
3. **Structural coherence.** The draft listed symmetry/fractal coherence as
   evidence basis (e) while also calling it not-yet-testable; 0054 does not
   include it. This contract keeps it non-gating until Milestone F defines
   a testable criterion.
4. **Exoteric/esoteric evidential weight.** Open in the draft, unaddressed
   in 0054. Until defined, neither stream alone promotes (§2, §6).
5. **Testimonial bar.** Neither source gives testimony its own bar; §4.4
   keeps it that way pending an owner decision.
6. **Record schema gap.** §7 requires fields the current assertion store
   does not have. Schema design is implementation work after acceptance;
   capacity limits (4096 assertions, 4 premise IDs) may bind and must be
   addressed explicitly, not worked around silently.
7. **Threshold numbers.** This contract sets the shape of the bar; the
   calibrated per-domain numbers come from the §9 fixture measurements and
   are recorded as policy versions, not chosen in advance.

## 11. Relationship to milestones

- Stage D (PR #133) implemented PROPOSED-only entry and ACCEPTED-only
  consult; teach/query validation (PR #172) made the teach path honest.
  Neither implements promotion.
- D3 (experiment + promotion loop) remains blocked until the owner accepts
  this contract (or an amended version), the §9 tests pass, and the owner
  enables basis by basis. `experiments.c` reward/penalty emission is a
  separate held item (PR #159) and is not evidence under §6 either way.
- D4 forgetting/rollback and D5 reactor outcome scoring do not depend on
  this contract and do not promote anything.

## 12. Acceptance

Owner acceptance of this document — as written or amended — is the decision
that unlocks building the promotion evaluator and record schema. It does not
enable promotion; enabling is the separate per-basis decision in §9. Until
then: PROPOSED stays PROPOSED, and this contract promotes nothing.
