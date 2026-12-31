# External-agent surface (lane AX, slice 1)

The in-process record behind [agent onboarding](AGENT_ONBOARDING.md):
how other agents join, claim work, propose, review, and learn from
the record — implemented in `external_agent.c/.h`, infrastructure
beside `node_bus`/`rsi_loop`, not a registered stock module, with
no production caller yet.

## What it does

- **Agent cards.** A caller-asserted unique name plus a claimed
  capability mask (propose / review / research / evaluate). A claim
  is a statement, not a grant, and identity here is not
  authentication.
- **Exclusive lane claims.** One active claim per lane and one per
  agent, with base commit and scope recorded verbatim. Release is
  explicit — completed, blocked, or handoff — and the claim record
  is retained after the lane frees.
- **Digest-bound proposals.** Submission requires the propose
  capability and an owned active claim. The candidate digest must
  be new, so the same candidate cannot be re-rolled under a softer
  bar; the bar (minimum gain, maximum regressions, held-out sample
  floor) is fixed at submission and no API moves it.
- **Peer review without self-dealing.** Reviewing requires the
  review capability, a stated basis, and a different author; one
  recorded opinion per reviewer. Pass / fail / abstain are all
  counted. A review is evidence, never a verdict.
- **System verdicts only.** `external_agent_record_verdict` takes
  no agent id: no external agent can verdict a proposal, its own
  or another's. The system records pass / fail / abstain exactly
  once, after its own sandbox and held-out evaluation elsewhere
  (the RSI loop and its executor). Abstention is a counted
  outcome, not a hidden drop.
- **Credit and delta.** Credit counts recorded events only
  (reviews given, proposals the system passed). The append-only
  ledger hands entries out by copy, and
  `external_agent_delta_since` returns everything after a sequence
  number a returning agent last saw, with truncation visible in
  the returned total. The record is the curriculum.

## Authority boundary

Registration, claims, proposals, reviews, and credit confer **no
authority**: `external_agent_is_authoritative()` is always false,
for every agent, at every credit level. Nothing here promotes
knowledge (PROPOSED → ACCEPTED is not decided here), promotes or
integrates code, merges, or executes anything. Fail-closed
throughout: unknown or duplicate agents, colliding claims,
proposals without an owned claim, self-review, duplicate review,
duplicate digest, and malformed strings reject with state
untouched; a full ledger rejects the operation rather than
recording it partially.

## Honest limits

No network transport, authentication, persistence, or sandbox in
this slice, and no production caller yet. Wiring this record to
the coordination files, the RSI executor's verdicts, and a real
transport is later work; the breakthrough claim — other agents
joining, contributing, and getting smarter from the project —
stands only when those callers exist and the loop actually runs.
