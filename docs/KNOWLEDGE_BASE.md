# Knowledge base: self_map, self_model, world_model

Owner direction (2026-12-21): there should be a
`self_map` / `self_model` / `world_model` type knowledge base.
`knowledge_base.c/.h` is that unified store: three domains, one
query surface, infrastructure beside `node_bus`, not a registered
stock module. Production caller (Lane AI): the one-shot `self`
command rebuilds it per invocation from the compiled module
registry and live bus adoption count; no persistence and no
world facts are invented by that command.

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

## Relation to existing stores

`knowledge_graph` remains the canonical assertion store and the
`world_model` stock module remains its producer-report surface.
This layer unifies self/world querying; migration of callers is
follow-up work, not claimed here.

## Invariants

Fail-closed: invalid, duplicate, oversize, non-finite, or
inconsistent input rejects with the store untouched. Nothing is
truncated, guessed, or silently promoted. Query truncation is
reported by total-count return values.
