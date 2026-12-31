# Perception fusion and action selection

Two registered modules with full underscore names, added as
necessary functioning-AGI substrate. Registration count is now
271. Neither module claims a device, an actuator, or capability
beyond what its tests demonstrate.

## `perception_fusion`

Bounded multi-source fusion (`perception_fusion.c/.h`, max 16
channels). Each channel has a reliability in (0,1] and a
freshness window. Samples are rejected and counted when the
channel is unknown, the value/confidence is non-finite,
confidence is outside [0,1], or the timestamp moves backwards.
Fusion is a reliability-and-confidence weighted mean over fresh
channels, reporting weighted disagreement (standard deviation),
sources used, and sources stale.

Fusion **abstains** — counted, output untouched, nothing
fabricated — when fewer than `min_sources` fresh sources exist,
total weight is below `min_total_weight`, or disagreement
exceeds `max_disagreement`. Handler: exact binary `MSG_NOTIFY`
`PerceptionFusionSampleMsg`; remote origin refused. Harness
routes: `sensors -> perception_fusion -> cognition` (declared
fabric links; producers must still supply samples explicitly —
no sensor device is claimed).

## `action_selection`

Bounded gated selection (`action_selection.c/.h`, max 32
candidates). Score is `expected_value - risk_penalty*risk -
cost_penalty*cost`. The best candidate is selected **only** if
both caller-supplied gate interfaces allow it: a safety gate
and an ethics gate. Missing gate, either refusal, invalid
candidates, an empty set, or a best score at/below the
abstention floor all produce a counted abstention, never a
default action. Selection executes nothing; it returns a
decision record for a caller to enact or refuse again. The
harness installs the handler but deliberately installs **no
gates**, so production selection abstains fail-closed until a
caller wires real safety/ethics verdicts. Handler: exact binary
`MSG_REQUEST` `ActionSelectionCandidateMsg`; remote refused.
Harness routes: `cognition -> action_selection -> motor`
(declared links only; no actuator behavior claimed).

## Tests

`tests/test_perception_fusion_action_selection.c` pins fusion
weights/disagreement, every counted reject, stale/disagreement/
few-source abstention, handler exactness and remote refusal,
no-gate/safety-refusal/ethics-refusal abstention, best-score
selection, and below-floor/empty abstention.
