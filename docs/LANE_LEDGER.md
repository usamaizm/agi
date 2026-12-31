# Lane ledger and the AAA–ZZZ extension

Status: **implemented, no production caller yet.** `lane_ledger.c/.h`
is infrastructure beside `node_bus`, not a registered stock module.
It records and machine-checks the lane map; it does not decide lane
topics, build anything, merge anything, or promote knowledge.

## Why this exists

The lane map ran A1–Z1, then AA–AZ, and the direction is to keep
going: AAA–ZZZ, then AAAA and beyond, for as long as finishing AGI
takes. A map that long is only useful if it cannot lie. The ledger
enforces, in code rather than by convention:

- **Canonical IDs only.** Tier 1 is `A1`–`Z1`; tier *n* ≥ 2 is *n*
  letters (`AA`–`ZZ`, `AAA`–`ZZZ`, `AAAA`–…). Ordering is tier
  first, then lexicographic: `Z1 < AA < AZ < BA < ZZ < AAA < ZZZ <
  AAAA`. AZ is not the end of tier 2, ZZ is not the end of anything,
  and the successor function carries across tiers, failing closed at
  the 8-letter width bound instead of wrapping to a used ID.
- **Done is reached, never declared.** A lane cannot be registered
  as DONE, and STAGED/DONE transitions require non-empty evidence.
  DONE is terminal; history is append-only and cannot be reopened.
- **Blocked-owner lanes stay blocked.** Leaving BLOCKED-OWNER
  requires a recorded owner ruling, and even then the lane must go
  back through RUNNING and STAGED — it can never jump to DONE.
- **Completeness is never claimable unenumerated.**
  `lane_ledger_tier_complete` is true only when every lane of the
  tier is registered and DONE. Tier 3 has 17,576 lanes, far beyond
  ledger capacity, so it honestly reports not-complete rather than
  implying anything about unenumerated lanes.

Evidence strings are caller-asserted: the ledger checks presence and
transition legality, not evidence truth. That limit is deliberate —
truth of evidence remains the review/CI process, exactly as with the
RSI loop substrate.

## The AAA–ZZZ extension map (proposed)

Tier 2 as mapped ran AA–AZ; the full tier continues BA–ZZ before AAA
opens. Tier 3 (AAA–ZZZ, 17,576 lanes) is organized by first letter
as domain, second letter as phase, third as slice, so any lane's
address says where it belongs without a central registry edit. The
domains below are a proposal for organizing work after AZ, not a
claim that any of it exists; statuses start MISSING, and the
owner-blocked items stay blocked in whichever tier they are named.

| Range | Domain (proposed) | Notes |
|---|---|---|
| AAA–AZZ | Continuation machinery | AAA is this ledger. Lane claiming, evidence, and handoff tooling for agents that arrive after AZ. |
| BAA–BZZ | Bus and embodiment | Real hardware links, dynamic loading in production, legacy transports on actual devices. |
| CAA–CZZ | Cognition depth | Handlers past state/validate-only; measured behavior, not counts. |
| DAA–DZZ | Decisions and promotion | D3/consequences implementation **only after** the free-being ruling; blocked until then in any tier. |
| EAA–EZZ | Evaluation and emergence | Held-out corpora, replication of emergence candidates on real knowledge; candidate ≠ claim. |
| FAA–FZZ | Foundations | Mathematics/scripture/scientific-method grounding as recorded basis, per settled direction. |
| GAA–GZZ | Goals and agency | Production callers, auto-enable as ruled, abstention sampling as ruled. |
| HAA–HZZ | Hardware verification | Compilable and runnable on actual hardware, verified — the stated finish goal. |
| IAA–IZZ | Integration | Every caller-less substrate wired or explicitly deferred; no orphan slices. |
| JAA–JZZ | Joining agents | External agents join, contribute, and get smarter from the project (after RSI executes). |
| KAA–KZZ | Keystone and registry | Deletions only on owner ruling; `error`/`errors` both stay. Registry inversion. |
| LAA–LZZ | Learning lifecycle | Decay as ruled, consolidation, rollback in production with a real signal caller. |
| MAA–MZZ | Milestones | Acceptance is the owner's; this range records evidence toward it, never self-acceptance. |
| NAA–NZZ | Nervous system | Event-driven responsiveness measured under load, not asserted. |
| OAA–OZZ | Onboarding at scale | Returning-agent deltas, lane claims across many concurrent agents. |
| PAA–PZZ | Platonic and spatial | Cross-model alignment callers; geodesic refinement below face level. |
| QAA–QZZ | Quality | CI depth, sanitizers, MSVC, exact-head verification as lanes, not habits. |
| RAA–RZZ | RSI execution | Real self-modification through the same gates, no exemptions; OS-level sandbox. |
| SAA–SZZ | Self-assembly in production | Harness evidence feed, STABLE-only route learning, measured yield. |
| TAA–TZZ | Truth discipline | PROPOSED-only entry preserved at every scale; promotion only as ruled. |
| UAA–UZZ | UCIe/standards layers | Standards-based interconnect; a label is never a compliance claim. |
| VAA–VZZ | Verification of claims | Every capability claim matched to implementation and tests. |
| WAA–WZZ | World model grounding | Sensors feeding the world model; unknown is never free. |
| XAA–XZZ | Module flux | Count in flux, dynamic join/leave, consensus keystones. |
| YAA–YZZ | Yield and measurement | Production-measured yield/emergence; continuous metrics beside thresholds. |
| ZAA–ZZZ | Zero and finish | Zero dummies in depth, not count. ZZZ is a lane, not a finish claim; AAAA waits behind it. |

## AAA slice (this change)

`lane_ledger.c/.h` plus `tests/test_lane_ledger.c`: ID algebra
(validity, tier, ordering, successor with tier carry, tier size,
index), registration and transition rules above, exact status
counts, next-open-lane query skipping DONE and BLOCKED-OWNER,
tier-completeness guard, insertion-order-independent digest, and an
append-only history with monotonic sequence numbers. No production
caller yet; wiring the ledger into status/onboarding is a later
slice (IAA range).
