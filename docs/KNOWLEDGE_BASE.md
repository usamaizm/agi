# Knowledge base: self_map, self_model, world_model

Owner direction (2026-12-21): there should be a
`self_map` / `self_model` / `world_model` type knowledge base.
`knowledge_base.c/.h` is that unified store: three domains, one
query surface, infrastructure beside `node_bus`, not a registered
stock module. Production caller (Lane AI): the one-shot `self`
command rebuilds it per invocation from the compiled module
registry and live bus adoption count; no persistence and no
world facts are invented by that command. Production caller:
`harness_connect` also populates
self_map (adopted stock nodes + infra, declared edges) and
self_model (honest capability levels; VERIFIED only with
measured evidence — e.g. dynamic_loading is CLAIMED: the
dynload substrate exists but has no production caller) and
exposes the store read-only via
`harness_knowledge_base()`. world_model starts empty — wiring
fabricates no world fact.
stock module. Production callers: the one-shot `self` command
rebuilds self_map/self_model per invocation from the compiled
module registry and live bus adoption count, then loads persisted
world facts; `agi kb add|query|retract` writes and reads those
facts across invocations. No world facts are invented by either
command.

## Domains

- **self_map** — module topology: nodes with kind
  (module/infra/external/legacy), keystone tier
  (keystone/supporting/merge/remove/unknown), and presence
  (present/absent/unknown); edges declared vs learned.
  Neighbor and tier-count queries.
- **self_model** — capabilities and limits with honesty levels:
  UNKNOWN, CLAIMED, VERIFIED, ABSENT. VERIFIED requires recorded
  evidence; assertion alone stays CLAIMED. Limits are stated
  text, never implied.
- **world_model** — spatial/temporal facts with epistemic
  status. Facts enter PROPOSED only; promotion to ACCEPTED
  requires a recorded basis (mathematical, corroboration,
  prediction, scriptural, measurement); retraction is explicit
  and retained, ids monotonic and never reused. Optional
  regular-grid cell and validity interval; queries by
  subject/predicate/status, spatial box, and time.

## World-fact persistence

`kb_world_save` / `kb_world_load` persist the world_model domain
only, to `knowledge_base.dat` by default (relative to the working
directory, like the other stores). Self_map and self_model are
never restored from disk: they are rebuilt from measured wiring
each invocation, so a stale file cannot claim module presence or
a VERIFIED capability.

Save is durable and atomic: serialize to `knowledge_base.dat.tmp`,
check every write, fsync, rename over the destination, fsync the
parent directory (POSIX). A failed save leaves the previous file
byte-for-byte intact; invalid in-memory state refuses to save.

Load is an import, and imports enter PROPOSED: a fact stored
ACCEPTED loads as PROPOSED with its basis cleared and must be
re-promoted in-process with a recorded basis — editing the file
cannot promote knowledge. There is deliberately no `kb promote`
CLI verb. RETRACTED facts stay retracted; a load never resurrects
them. Fact ids and `next_fact_id` are preserved, so ids are never
reused across invocations. The format (`# AGI-KB 1`, escaped TSV,
FNV-1a checksum, end marker) is validated whole into a candidate
first — header, counts, strict numeric fields, id ordering,
duplicate live triples, stored status/basis consistency — and a
malformed file leaves the live store untouched and is refused by
the CLI rather than overwritten. A missing file is not an error:
it loads as no facts yet.

`agi kb add <subject> <predicate> <object> [source]` records one
fact PROPOSED (confidence 0.5) and persists it before confirming;
a failed save is reported as memory-only, never as persisted.
`agi kb query [subject] [predicate]` lists matching facts with
their status, or abstains explicitly when none match — absence is
not negation. `agi kb retract <id>` retracts and persists; the
record is retained.

## Relation to existing stores

`knowledge_graph` remains the canonical assertion store and the
`world_model` stock module remains its producer-report surface.
This layer unifies self/world querying; the harness is a
caller. Cognition/world producers migrating onto it is
follow-up work, not claimed here.

## Invariants

Fail-closed: invalid, duplicate, oversize, non-finite, or
inconsistent input rejects with the store untouched. Nothing is
truncated, guessed, or silently promoted. Query truncation is
reported by total-count return values.
