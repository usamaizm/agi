# Agent Card and task lifecycle

Frontier slice 9: an Agent-Card-shaped capability advertisement
generated from measured wiring, plus the open-task lifecycle
(claim → work → review → merge) as fail-closed code.
`agent_card.c/.h` sits beside `knowledge_base`, not a registered
stock module.

## Card generation

`agent_card_build` derives every capability field from a
`KnowledgeBase` self_map/self_model:

- **Skills** are exactly the capabilities recorded `VERIFIED` with
  evidence; each skill carries its evidence count and stated limit
  so the advertisement is traceable to the record. A `VERIFIED`
  record with zero evidence rejects the whole card.
- **Claimed** capabilities are listed under
  `claimed_not_advertised`, never as skills. **Absent**
  capabilities are listed as absent. **Unknown** capabilities are
  counted, not listed.
- **Measured wiring** counts nodes by presence
  (present/absent/unknown) and edges declared vs learned, from the
  self_map as recorded — nothing is inferred.
- Identity text (name, description, version) is caller-declared,
  validated, and bounded. If the self_model records more
  capabilities than the card can list, building fails rather than
  truncating into a misadvertisement.
- `agent_card_render_json` emits the card as JSON with string
  escaping; a too-small buffer fails closed instead of producing a
  truncated card.

## Honest ceiling

This is interop *shape*, not network presence. There is no server,
no URL, no discovery transport, and no identity/trust layer; the
rendered card states `"network_discovery":false`,
`"authenticated_identity":false`, and `"transport":"none"`.
Claimant strings are self-declared labels for the claim protocol,
never authenticated identities, and no discovery claim is made
until a transport is actually wired and measured.

## Task lifecycle

`AgentTaskBoard` encodes the open-task protocol:

- Tasks are added **open and unassigned**; nobody is named at
  creation. Owner-blocked tasks reject claims with
  `AGENT_CARD_ERR_BLOCKED` until the owner rules.
- **First valid claim wins**; a second claim fails closed.
- Transitions are claim → working → review → merged, with
  changes-requested looping review back to working, release
  returning a claimed/working task to open, reject from
  claimed/working/review, and withdraw only before any claim.
- Start/submit/release require the recorded claimant; submitting
  for review requires a non-empty artifact reference; **merge
  requires review state plus an exact-head-green record**.
- Every invalid transition rejects with the board untouched, and
  each task counts its recorded transitions.

## Limits

In-process records only: no persistence, no network transport, no
production caller yet (a `self`-command card print and board
loading from the open-tasks surface are follow-up slices). The
lifecycle records protocol state; it does not perform merges,
reviews, or CI checks itself — `exact_head_green` is a recorded
input from whoever verified the head.
