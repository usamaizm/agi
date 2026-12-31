# Collaboration protocol: machine-enforced multi-agent coordination

Status: implemented as infrastructure (`collaboration.c/.h`, beside
`node_bus`/`rsi_loop`), tested by `tests/test_collaboration.c`, with
**no production caller yet**. It executes nothing, merges nothing,
and promotes no knowledge.

This is the executable form of the rules in
[agent onboarding](AGENT_ONBOARDING.md) (lane claims) and
[agent collaboration](AGENT_COLLABORATION.md) (roles, independent
review, preserved dissent). Those pages remain the human-readable
contract; this module is how a caller enforces it fail-closed
instead of trusting every agent to remember it.

## Protocol

1. **Register.** A named agent declares a role mask (builder,
   mathematician, architect, red team, evaluator, synthesizer).
   Roles are task assignments, not identities or credentials.
   Duplicate names reject.
2. **Claim.** One lane, one branch, one scope, recorded with the
   base commit it started from. A lane has at most one active
   claim and an agent holds at most one active lane — parallelism
   is many agents claiming distinct lanes at the same time, never
   one agent smeared across scopes or two agents in one lane.
   The high-water mark of simultaneous claims is tracked
   (`max_parallel`), so parallelism is measured, not asserted.
3. **Signal.** Only the owner may heartbeat or report a blocker,
   and ticks never regress for a claim. Blockers are recorded the
   moment they appear; silent stalls have nowhere to hide.
4. **Hand off or release.** Handoff is explicit, to an idle
   registered agent, with base/scope/history carried over.
   Release requires an outcome (completed / blocked / abandoned)
   and a reference (PR number, staged path, or blocker). A
   released lane may be claimed again as a new claim; the old
   claim stays on record.
5. **Review independently.** Nobody who ever owned a claim — first
   owner or handoff recipient — may review it, and each reviewer
   reviews at most once, always with an evidence reference.
   Abstention is counted, never hidden and never an approval.
6. **Preserve dissent.** An objection blocks consensus until its
   own reviewer resolves it with evidence. Nobody can erase
   someone else's minority report.
7. **Consensus is coordination, not truth.** It is reached only
   when a pre-declared approval floor is met and zero objections
   are unresolved. A unanimous review can still be wrong; the
   record is what later agents learn from.

Every transition appends one entry to an append-only ledger
(register / claim / blocker / handoff / release / review /
objection-resolved), handed out by copy. A deterministic digest
covers protocol state for integrity checks; it is not
authentication.

## Honest limits

- Identities and evidence references are caller-asserted strings.
  The module checks protocol shape — exclusivity, independence,
  monotonicity, completeness — not whether an agent is who it
  claims or whether cited evidence is sound.
- No production caller yet: nothing in the shipped binary claims
  lanes or records reviews through this module. Wiring it into
  the harness/status surface is a later slice.
- Bounded in-memory state (64 agents, 128 claims, 256 reviews,
  512 ledger entries); capacity exhaustion rejects fail-closed
  with state untouched. No persistence yet.
- Knowledge promotion (PROPOSED → ACCEPTED) is not decided here,
  and consensus here never promotes anything.
