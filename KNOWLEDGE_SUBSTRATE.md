# Knowledge Substrate Architecture

Status: proposed architecture contract; not yet implemented.

## Purpose

The runtime currently has several overlapping stores: taught facts in `KnowledgeState`, concepts and relations in `SemanticMemoryState`, triples in the `kg_*` core, and additional representations in cognition and episodic memory. These stores have different owners and persistence paths. A fact written to one is not guaranteed to be visible to the others.

This document defines the target contract for unifying semantic knowledge without replacing specialized memory systems or claiming that the current implementation already satisfies it.

## Architectural decision

Adopt one canonical semantic knowledge substrate, implemented initially by the existing knowledge-graph core after it has been extended with a typed, metadata-bearing fact API.

The graph is authoritative for durable semantic assertions and relationships. Other systems remain specialized projections or consumers:

- Working memory: temporary activation/context for the current task; not authoritative.
- Episodic memory: records of experiences and observations, including source references; not a duplicate fact database.
- Cognition: hypotheses, goals, plans, and reasoning state; may propose assertions but does not silently make them trusted facts.
- Taught-fact interface: becomes an adapter that writes/query canonical assertions rather than maintaining an independent fact list.
- Semantic-memory module: becomes an adapter/cache over canonical concepts and relations; it must not independently own conflicting copies.
- Knowledge graph: canonical semantic assertion store and query substrate.

## Canonical assertion model

A canonical assertion must contain:

- Stable assertion identifier.
- Subject, predicate, and object.
- Value kind (entity, text, number, boolean, or timestamp) and an unambiguous representation.
- Provenance: source type, source identifier, and optional episode/reference.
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

### Phase 4 — Consumers and feedback

- Make cognition query the substrate for reasoning.
- Link episodic records to assertion provenance.
- Make working memory cache references/views rather than authoritative copies.
- Add contradiction and confidence evaluation with explicit policy gates.

### Phase 5 — Durable application generations

- Move all store loading out of module initializers and under one coordinator.
- Add staged-path support to every store.
- Write and validate a complete generation before atomically switching the active generation pointer.
- Test interruption at every write/commit boundary and recovery to the last complete generation.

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
- Introducing a network database or distributed consensus system.
- Promising cross-store atomicity before staged persistence exists.

## Current implementation status

The above is a target contract. On the current `main` branch, the stores remain separate. The open cognition snapshot work and canonical state-lifecycle work are not equivalent to this semantic unification and must be reviewed/merged independently. No runtime behavior is changed by this document.
