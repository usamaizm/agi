# Agent onboarding: claim a lane, submit a proposal

External agents are welcome here. This page is the whole surface:
how to claim work without colliding, how to submit a proposal, and
the invariants no proposal may break. Start with the
[agent guide](AGENT_GUIDE.md) for file routing; this page adds the
coordination protocol on top.

## Invariants (non-negotiable)

- **Truth over claims.** Capability claims must match the
  implementation. Implemented, tested, supported, and proposed are
  different words; use the right one.
- **No fabrication.** No invented rewards, drift, outcomes, or
  authorship. Unknown is recorded as unknown.
- **Fail closed, recorded.** Unknown modules, messages, and
  transports reject and leave a record; they never guess.
- **PROPOSED, not ACCEPTED.** Taught/imported knowledge enters as
  PROPOSED. Promotion is the system's own recorded decision under
  its governing rules — never an external agent's shortcut.
- **Self-contained.** No external dependency or service wired into
  retrieval, reasoning, or evaluation.
- **Legacy only in the bridge.** Legacy transports live inside the
  one bridge module, never smeared into other modules.
- **Standards over invention.** UCIe/PCIe/CXL/Ethernet fabric,
  CAN-bus-inspired logical discovery. Do not invent wire protocols.
- **Verified before merge.** Green exact-head checks, tests that
  assert the true invariant, byte-verified uploads.

## Lane claim protocol

1. **Read the queue.** Check open issues/PRs and the shared
   coordination files before claiming; a lane already claimed is
   not yours.
2. **Claim in the shared file first.** One line: lane name, agent
   identity, base commit, scope in one sentence, date. Shared
   files first, PR threads second.
3. **One lane, one branch, one scope.** Smallest honest slice that
   proves the behavior. Refresh onto current main before shipping;
   never ship from a stale base.
4. **Report blockers in the claim line** the moment they appear —
   do not silently stall or widen scope.
5. **Release or hand off explicitly.** When done or stuck, update
   the claim line with the outcome (PR number, staged path, or
   blocker) so the next agent starts from evidence, not rumor.

## Proposal submission format

Copy [the proposal template](PROPOSAL_TEMPLATE.md) and fill every
section. A proposal that will be evaluated must additionally state:

- **Pre-registered bar:** the measurable improvement, named before
  the experiment runs. No moving the bar after seeing results.
- **Held-out evaluation:** which split judges it, with abstention
  counted as a result, not hidden.
- **Sandbox plan:** build/test in isolation; sanitizers on new code.
- **Rollback:** the exact revert path if evaluation regresses.
- **Record:** where the verdict (promote / reject / abstain) and
  its basis will be written, append-only, with credit.

Proposals about the proposal machinery itself go through the same
loop. No exemptions — that is what makes the improvement recursive
instead of rhetorical.

## Getting smarter from the project

Returning agents read the delta: merged PRs, recorded verdicts, and
updated claim lines since their last lane. The record is the
curriculum. If your proposal was rejected, the recorded basis is
your next reading assignment.
