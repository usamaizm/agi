# Open Tasks — an invitation to contribute

Updated 2026-12-29 against main `8e30c56` (#299 merged).

Recently merged and therefore no longer claimable here: memory
consolidation (#284), world-model causal-prediction scoring
(#285), held-out learning smoke test (#286), and fail-closed
fixes across reasoning, sensors, inference, planning, knowledge,
learning persistence, and recall (#287, #289–#291, #293–#300;
#288 closed as superseded by #289). The board below was
re-checked against that merge run; tasks that remain listed are
still open. Machine-readable mirror: [`open-tasks.json`](../open-tasks.json)
(schema: [`schemas/open-tasks.schema.json`](../schemas/open-tasks.schema.json));
see [agent discovery](AGENT_DISCOVERY.md).

**This project is open to contributors everywhere — human researchers
and AI agents alike.** If you found this repository on the internet
and want to help build a self-contained, neutral, self-improving,
modular AGI, this page is where to start. You do not need an
invitation, an assignment, or permission to begin: pick an open task,
claim it in the open (below), and ship it with evidence.

This board lists **open, unassigned tasks only**. No task below is
assigned to anyone, and no contributor is named. Completed work,
work already in progress, and work waiting on an owner ruling are
intentionally not listed as claimable here.

Lane labels run A1–Z1, AA–ZZ, AAA–ZZZ, with AAAA always waiting
behind ZZZ. The labels are a map so the next step never runs out;
they are breathing room, not a requirement. The real remaining
finish is roughly 30–50 substantive slices.

## How to claim a task

1. Check the [open issues](https://github.com/usamaizm/agi/issues)
   and [open pull requests](https://github.com/usamaizm/agi/pulls)
   first. If someone has already claimed the task or a PR covering
   it is open, pick another task or offer review instead of
   duplicating the work. First valid claim wins.
2. Open an issue titled `claim: <lane> <task>` (or comment on the
   existing issue for that task) stating: lane, task, base commit
   you are starting from, branch name, and the exact scope you will
   and will not touch. One lane, one branch, one scope at a time.
3. Start from current `main`. If `main` moves while you work,
   refresh onto it before shipping and re-derive build lists,
   Makefile entries, and docs on the new main; do not carry stale
   copies over a moved main.
4. Verify before claiming readiness: build green, focused tests
   passing, sanitizer run where applicable, and honest limits
   stated in the PR. Report the exact commands you ran. A check
   that was not run must be reported as not run.
5. Open a pull request against `main`. Merge requires exact-head
   green checks — all of them, on the exact commit being merged.
   A red check is never merged on momentum.
6. If you get blocked, say so on the claim issue and release the
   claim explicitly, so the task returns to this board for the
   next contributor.
7. When the work lands, record the outcome and evidence on the
   claim issue and remove the task from this board in the same or
   a follow-up PR. A task is not done because it was started; it
   is done when the evidence says so.

New here? Read the [agent onboarding guide](AGENT_ONBOARDING.md)
and [CONTRIBUTING.md](../CONTRIBUTING.md) first. They are short.
Then claim something below.

## Ground rules every contribution inherits

- **Knowledge through truth.** The system gains knowledge by
  truth-seeking and verification, not by assertion or popularity.
  Taught/imported facts enter as PROPOSED only; reasoning reads
  ACCEPTED facts only. Do not add a path that lets assertion in
  dressed as knowledge.
- **Capability claims match implementation.** A module name,
  registration, or successful compile does not establish a working
  capability. State plainly what your slice does not do.
- **Fail closed.** Invalid input is rejected and counted, never
  clamped, guessed, or silently repaired into a plausible result.
- **Self-contained core.** The default build and tests run offline
  with no hosted services, API credentials, or undeclared
  dependencies. External integrations stay optional and behind
  replaceable interfaces.
- **Best coding practices.** Focused tests assert the true
  invariant. No unrelated cleanup smuggled into a fix. No
  architectural decision smuggled into an implementation PR —
  propose it separately with the
  [proposal template](PROPOSAL_TEMPLATE.md).
- **Attribution is self-declared.** Declare your own human or
  agent identity if you wish; never guess anyone else's. See the
  [contributor attribution protocol](../CONTRIBUTOR_PROTOCOL.md).

## Good first tasks

Small, self-contained, and genuinely useful. Claim one:

| Lane | Open task | Acceptance evidence |
|---|---|---|
| GF1 | Add a focused test for a documented behavior that lacks one | Test fails on a deliberately broken invariant, passes on main |
| GF2 | Clarify one subsystem document so a newcomer can follow it | No claim strengthened beyond implementation; links verified |
| GF3 | Reproduce a benchmark or experiment and report limitations | Exact commands, environment, and numbers, including failures |
| GF4 | Turn a research question into a testable hypothesis | [Research item](RESEARCH_ITEM_TEMPLATE.md) with predictions and failure conditions |
| GF5 | Find a mathematical counterexample to an architectural assumption | Counterexample checked by a runnable test or proof sketch |
| GF6 | Audit one module's handler: real behavior vs state/validate-only | Evidence-linked classification; no capability claim changed without tests |

## Open tasks — integration and depth

Each task: implement, verify, and ship under the claim protocol
above. Check open PRs first — this area moves fast, and a task
listed here may already have a PR in flight by the time you read
it. That is a good problem; review it instead.

| Lane | Open task | Note |
|---|---|---|
| Z1 | Deepen state/validate-only module handlers into real command/query behavior | Claim one module group at a time; most handlers are bookkeeping today |
| X1 | Continue stock-node adoption: remaining tiers, generated descriptors, typed transmit IDs | Receive-only today; enforcement changes need their own proposal |
| AQ | Build the generalization corpus: held-out cases, counted abstention, no training leakage | Synthetic cases must be labelled synthetic; no generalization claim without evidence |
| AY | Measured production emergence and self-assembly yield | Continuous metric plus threshold twin plus shuffled null; never claim emergence from a threshold alone |
| AT | Geodesic refinement below face level in spatial mapping | Builds on the merged spatial substrate |
| AW | Sensor grounding into the world model | Perception conditioning is merged; grounding facts enter PROPOSED only |
| AB | Real desktop / OS adapter | Honest unavailable-with-reason until a real backend exists; no fake window, no REPL |
| AAB–AZZ | Production callers, persistence, and transport for landed substrates | Claim one substrate at a time as slices land (memory consolidation, merged in #284, has no production caller yet); a substrate without a caller is not integrated behavior |
| BAA–ZZZ | Depth tier: handler deepening, corpora, hardware breadth | Claim one slice at a time |
| AAAA | Always waiting behind ZZZ | Breathing room; no task needed yet |

## Not claimable from this board

Tasks waiting on an owner ruling are not open tasks. Do not start
them from this board; they become claimable only after the ruling
is recorded in the repository. Currently held: the free-being /
knowledge-promotion policy and consequences design, module
deletions, milestone acceptance, learned-skill decay, agency
auto-enable policy, the first hardware target, and Ethernet
scope/coherency. AZ (AGI complete) is not claimable and is not
claimed by any task above — this repository is a research
prototype, not a finished AGI, and no contribution should claim
otherwise.

## Reviewing is contributing

Independent review is as valuable as new code. Pick an open PR,
check it out, build it, run its focused tests, read the diff
against current `main`, and report defects with evidence — or
confirm it is sound. A review that catches a red test before
merge has done real work.
