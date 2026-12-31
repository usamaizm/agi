# Memory consolidation

`memory_consolidation.c/.h` is a deterministic episodic-to-semantic
consolidation engine. It sits beside `node_bus` and
`knowledge_base` as infrastructure: not a registered stock module,
with a production caller: `agi consolidate` runs one pass over
the live episodic store and prints the report. The caller is
report-only — candidates stay PROPOSED, tombstones are printed,
and nothing is deleted, written to knowledge, or persisted by
the command. The legacy episodic consolidator still runs in the
harness; replacing it is a separate slice.

## One pass

`mc_consolidate(episodes, count, now, policy, out)` is a pure
function of its inputs: caller-supplied tick, no wall clock, no
randomness, integer milli-units throughout.

1. **Cluster.** Episodes are processed in ascending id order and
   grouped by normalized token-set similarity (lowercase
   alphanumeric tokens, Jaccard index at or above the policy
   threshold). Input order never changes the report.
2. **Candidate.** A cluster becomes a semantic candidate only with
   at least `min_support` episodes, at least
   `min_distinct_sources` distinct sources, and mean effective
   significance at or above the policy floor. Repetition from one
   source is not corroboration. Candidates carry member ids,
   first/last seen, total recalls, and a bounded confidence
   (capped at 950/1000 — consolidation is never certainty).
3. **PROPOSED only.** Every candidate's status is
   `MC_CANDIDATE_PROPOSED`. Consolidation never accepts
   knowledge; promotion remains the system's own later judgment.
4. **Forget with tombstones.** Non-candidate episodes that are
   decayed below the forget threshold, never recalled, and old
   enough produce a retained tombstone (id, tick, effective
   significance, reason) instead of silent deletion. Candidate
   members are protected from forgetting in the same pass.
5. **Exact accounting.** Every input episode is a candidate
   member, a tombstone, or retained:
   `input == candidate_members + forgotten + retained`.

Effective significance decays by integer half-life (linear within
a period) plus a capped recall boost (+50 per recall, max +200,
total capped at 1000). `mc_replay_pick` replaces random replay:
highest effective significance, ties to the lowest id.

## Fail closed

Invalid policy, duplicate or zero episode ids, future timestamps,
empty or tokenless text, out-of-range significance, and capacity
overflow (256 episodes, 128 clusters, 32 members per cluster) all
reject with the output report untouched. Nothing is truncated to
fit.

## Limits

Similarity is token overlap, not meaning: paraphrases with no
shared tokens do not cluster, and shared tokens do not prove the
same claim — which is one reason candidates stay PROPOSED.
Source distinctness is by exact source string; two strings for
one real source would overcount corroboration, so callers must
use canonical source names. A pass is single-threaded. Wiring
into the harness (episodic store in, PROPOSED assertions with
`SRC_EPISODIC` provenance out, tombstones persisted) is the next
slice.
