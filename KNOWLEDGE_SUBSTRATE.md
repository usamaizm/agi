# Knowledge Substrate Architecture

Status: target architecture contract; implementation is partial. The canonical `kg_*` assertion core and epistemic metadata are implemented and tested in Milestone C. The `semantic_memory` adapter is partial (canonical writes plus a read cache); the normal taught-fact path is still separate, and unified cross-store adapters are not complete.

## Purpose

The runtime currently has several overlapping stores: taught facts in `KnowledgeState`, concepts and relations in `SemanticMemoryState`, triples in the `kg_*` core, and additional representations in cognition and episodic memory. These stores have different owners and persistence paths. A fact written to one is not guaranteed to be visible to the others.

This document defines the target contract for unifying semantic knowledge without replacing specialized memory systems or claiming that the current implementation already satisfies it.

## Knowledge is the primary direction

The system's central long-lived product is structured, revisable knowledge about the world—not a scalar reward score or a collection of disconnected module-local memories. The intended cycle is to acquire observations and testimony; represent claims with context and origin; connect claims to entities, relations, evidence, and models; reason while preserving uncertainty; identify gaps and hypotheses; test predictions; and revise knowledge while retaining history.

This is a research direction, not a claim that the current prototype performs the complete cycle.

Principles:

- **Shared infrastructure:** cognitive modules query and contribute through one canonical contract rather than creating competing authoritative copies.
- **Claims are not automatically facts:** inputs begin as observations or proposed assertions; acceptance is explicit and policy-governed.
- **Provenance and context are first-class:** preserve origin, acquisition method, time, assumptions, scope, and relevant conditions.
- **Uncertainty is explicit:** confidence, source reliability, evidence quality, and epistemic category are distinct.
- **Contradictions are retained:** conflicting claims coexist and are linked; never silently overwrite disagreement.
- **Revision is traceable:** corrections, retractions, and supersession preserve history.
- **Evaluation is capability-specific:** more stored records do not by themselves demonstrate more intelligence.
- **Learning is not synonymous with reward maximization:** a scalar reward may serve a bounded decision policy, but it is not the universal representation of progress or knowledge.

## Architectural decision

Adopt one canonical semantic knowledge substrate, implemented initially by the existing knowledge-graph core after it has been extended with a typed, metadata-bearing fact API.

The graph is authoritative for durable semantic assertions and relationships. Other systems remain specialized projections or consumers:

- Working memory: temporary activation/context for the current task; not authoritative.
- Episodic memory: records of experiences and observations, including source references; not a duplicate fact database.
- Cognition: hypotheses, goals, plans, and reasoning state; may propose assertions but does not silently make them trusted facts.
- Taught-fact interface: becomes an adapter that writes/query canonical assertions rather than maintaining an independent fact list.
- Semantic-memory module: becomes an adapter/cache over canonical concepts and relations; it must not independently own conflicting copies.
- Knowledge graph: canonical semantic assertion store and query substrate.

## Epistemic categories

Each assertion should declare the kind of knowledge it represents, because different claims require different validation methods:

- **Formal:** definitions, axioms, mathematical/logical statements, and proofs; validate against explicit premises and derivation rules.
- **Empirical:** measurements, observations, and experimental results; validate through methods, instruments, sampling, replication, and uncertainty.
- **Interpretive:** explanations, causal accounts, models, and hypotheses; evaluate explanatory scope, predictions, alternatives, and evidence.
- **Testimonial:** reports from people, historical records, and testimony; evaluate source, context, corroboration, and limits of first-person access.

The category does not determine truth. Keep provenance, context, evidence, confidence, and source reliability separate. High confidence is not proof; repeated statements from one source are not independent corroboration; fluent model output is not independent evidence.

## Canonical assertion model

A canonical assertion must contain:

- Stable assertion identifier.
- Subject, predicate, and object.
- Value kind (entity, text, number, boolean, or timestamp) and an unambiguous representation.
- Epistemic category (formal, empirical, interpretive, or testimonial).
- Provenance: source type, source identifier, acquisition method, and optional episode/reference.
- Context: time, place, conditions, assumptions, scope, and domain where relevant.
- Evidence references that support, weaken, contradict, or contextualize the assertion.
- Optional derivation with premise IDs and method.
- Confidence as a validated finite value in [0, 1].
- Lifecycle status: proposed, accepted, disputed, retracted.
- Created and updated timestamps.
- Optional validity interval and supersedes/retracts reference.

Do not collapse provenance into confidence. A source being trusted and an assertion being repeatedly observed are different dimensions. Do not overwrite a contradictory assertion: retain both assertions and represent the dispute explicitly.

## API contract

The implementation should expose operations equivalent to:

- add/propose an assertion with provenance and confidence;
- retrieve an assertion by stable ID;
- query by subject, predicate, and/or object;
- enumerate assertions for a concept;
- update lifecycle status through an explicit transition;
- retract/supersede an assertion without erasing its history;
- validate and serialize a complete snapshot.

All APIs must validate nulls, lengths, enum values, finite numeric values, and capacity/overflow. Returned data ownership must be explicit. Queries must have deterministic ordering or document that ordering is unspecified.

The initial implementation may use bounded in-memory storage, consistent with the existing C project. The API must not expose internal array layout as its long-term contract.

## Knowledge-change events, not a universal reward scalar

Modules should report typed, inspectable events such as `KNOWLEDGE_OBSERVED`, `ASSERTION_PROPOSED`, `EVIDENCE_ATTACHED`, `RELATION_DISCOVERED`, `CONFLICT_IDENTIFIED`, `KNOWLEDGE_GAP_IDENTIFIED`, `HYPOTHESIS_PROPOSED`, `PREDICTION_RECORDED`, `PREDICTION_TESTED`, `ASSERTION_ACCEPTED`, `ASSERTION_REVISED`, `MODEL_VALIDATED`, and `MODEL_WEAKENED`.

Events carry stable record IDs and operation metadata, not a second mutable copy of the claim. Subscribers retrieve canonical state. Delivery failure must not roll back a committed assertion; consumers need a resynchronization/query path. Guard against cyclic republishing.

A scalar reward is not required for knowledge acquisition, representation, reasoning, or scientific investigation. Reinforcement learning remains an optional technique for a specific sequential decision problem when its objective, feedback source, and evaluation protocol are defensible. Reward must not be treated as a universal measure of truth, understanding, or intelligence.

## Write and propagation rules

1. External input and module output begin as observations or proposed assertions, not automatically accepted facts.
2. An adapter submits the assertion to the canonical substrate with provenance.
3. The substrate validates and records it once.
4. The event/message layer publishes a typed knowledge-change event containing the assertion ID and operation, not a second mutable copy of the fact.
5. Interested modules query the canonical substrate by ID or query parameters.
6. Working memory may cache a reference or rendered view, but the canonical assertion remains in the substrate.
7. Episodic memory may retain the originating experience and link it to the assertion.
8. Cognition evaluates evidence and may propose status transitions; policy decides whether acceptance requires human approval.

Avoid synchronous cyclic event loops. A subscriber receiving a knowledge-change event must not republish the same change indefinitely. Event delivery failure must not roll back an already committed assertion; consumers need a resynchronization/query path.

## Consistency and concurrency

The first implementation should preserve the repository's current single-process execution assumptions and document whether calls are single-thread confined. If concurrent writers are introduced, protect mutation and snapshot operations with a defined synchronization strategy.

Do not claim distributed transactions. A successful assertion write means the canonical in-memory store accepted it; persistence success is a separate result. The application must surface persistence failures rather than reporting a durable write.

## Persistence contract

Persist the canonical substrate as a versioned snapshot with:

- magic bytes and explicit format version;
- fixed-width, endian-defined integer encoding;
- bounded record counts and string lengths;
- checksum over the payload;
- strict validation into a candidate state before replacing live state;
- temporary-file write, flush, sync, and atomic replacement;
- explicit missing-file versus malformed-file versus I/O-error results.

Cross-store generation manifests are a later phase. They are only valid after every participating store supports staged output and deferred loading. Do not add a manifest that suggests atomic recovery while legacy stores still write directly to their own files.

## Migration plan

### Phase 1 — Contract and characterization

- Document current owners, formats, initialization order, and write paths.
- Add tests that demonstrate current divergence between taught facts, semantic memory, and graph triples.
- Agree on assertion semantics and API ownership.

### Phase 2 — Canonical substrate API

- Extend the graph core with typed assertions, provenance, lifecycle status, stable IDs, and deterministic queries.
- Add round-trip, invalid-input, capacity, duplicate, contradiction, and corruption tests.
- Keep the legacy triple API as a compatibility adapter during migration.

### Phase 3 — Adapter migration

- Route `knowledge_add/query` through the canonical substrate.
- Route semantic-memory concept/relation operations through the same substrate.
- Replace direct duplicate writes with assertion references and typed change events.
- Preserve legacy file import as a one-time migration path; never silently discard unparseable records.

### Phase 4 — Cognitive consumers

- Make cognition query the substrate for reasoning.
- Link episodic records to assertion provenance.
- Make working memory cache references/views rather than authoritative copies.
- Add evidence evaluation and contradiction handling with explicit policy gates.

### Phase 5 — Discovery and understanding

- Identify missing relationships and knowledge gaps.
- Generate competing hypotheses with assumptions and predicted consequences.
- Record predictions before testing them.
- Use formal checks, experiments, observations, and independent critique as appropriate to the epistemic category.

### Phase 6 — Knowledge evolution

- Consolidate without erasing source records.
- Revise claims while preserving history.
- Evaluate retention, integration, prediction, transfer, and belief revision on held-out tasks.
- Improve representations and cognitive processes only through reproducible, reviewable experiments.

Do not build an autonomous discovery loop before the canonical representation, provenance, and evidence lifecycle are reliable.

### Phase 5 — Durable application generations

- Move all store loading out of module initializers and under one coordinator.
- Add staged-path support to every store.
- Write and validate a complete generation before atomically switching the active generation pointer.
- Test interruption at every write/commit boundary and recovery to the last complete generation.

## Evaluation

Measure knowledge capabilities, not raw record counts. Initial benchmark families should include retention across restart; entity and relationship integration; contradiction detection without deletion; evidence/source distinction; formal reasoning against explicit premises; predictions recorded before held-out observations; transfer with scope limits; belief revision with preserved history; and explanations exposing premises and derivations.

Every benchmark needs fixtures, baselines, acceptance criteria, failure cases, and reproducible results. A passing unit test proves only its tested contract.

## Acceptance criteria

The substrate is not considered integrated until tests prove that:

1. A fact submitted through the taught-fact API is queryable through graph and semantic APIs.
2. A concept/relation submitted through semantic memory is queryable through the canonical graph API.
3. Repeated submissions follow documented idempotency/update rules.
4. Contradictory assertions coexist with distinct provenance and explicit dispute status.
5. An event consumer can retrieve the committed assertion by ID.
6. Failed persistence does not get reported as durable success and does not corrupt the last valid snapshot.
7. Legacy data migration is tested with valid, empty, malformed, and truncated inputs.
8. The full Linux, sanitizer, and Windows CI matrix passes.

## Explicit non-goals

- Replacing episodic or working memory with a graph database.
- Claiming that a unified data model by itself creates general intelligence.
- Treating every generated or inferred statement as verified knowledge.
- Requiring a universal reward function or removing reinforcement learning as an optional technique.
- Introducing a network database or distributed consensus system.
- Promising cross-store atomicity before staged persistence exists.

## Current implementation status

The `kg_*` triple core is implemented and has focused tests. Milestone C
landed the typed assertion API on that core (`kg_assert_add/get/query_all`,
status transitions, supersession/retraction with history preserved),
add-time contradiction detection with dispute records, the KG v2 format
with v1 migration, the `reasoning_consult_query` activation route from
`cognition_cycle`'s reason step plus the one-shot `agi query` (`ask:`) command, the
sensor-promotion step (proposed only), the knowledge-change event
contract, and the semantic-web v2 format with strict load reporting.
`semantic_memory` currently submits concepts/relations to the canonical
store and maintains a read cache, but conflict/status propagation into that
cache is incomplete. The normal `teach:` command still calls
`knowledge_add()` and writes through the legacy `KnowledgeState` /
`knowledge.dat` path; it is not yet an adapter to the canonical store.
Still planned: the taught-fact adapter, persistence fixes
(`knowledge_load_merge`, `ltm_reload`, memory v2, `warning_mask`,
`memory_forget` wiring), the `migration` and `benchmarks` modules, the
checked-in fixture corpus, and a cross-store generation manifest (a later
phase by design). The existing stores remain distinct; see
[SYSTEM_MAP.md](SYSTEM_MAP.md) and [PERSISTENCE.md](docs/PERSISTENCE.md).
