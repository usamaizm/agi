# AGI finished assessment — measurable definition of done

**Date:** 2026-12-30
**Baseline assessed:** `main` at `749ea94` (#310), fresh clone, full HEAD
`749ea9408b880d49051b39ae1735a447cba6ef4b` verified. This refresh
re-measures the original `b2fc198` (#283) assessment after the
2026-12-29 merge run (#284–#291, #293–#300, #302, #308–#310;
#288/#292/#306 closed superseded; #301/#303/#304/#305/#307 held,
not merged at this baseline).
**Verdict: NOT FINISHED.** This document makes no claim that AGI is
complete, general, or ready. It defines the gates that must all pass —
with evidence, on merged main — before "finished" may be said, and ranks
the gaps between the baseline (plus the staged queue) and those gates.

Staged work is counted separately throughout. A staged slice closes a gap
only after it is merged on exact-head green CI and its production caller
(if the gate requires one) is observed running. Lane counts, file counts,
and module counts are inventory, never progress claims by themselves.

## Measured baseline at `749ea94`

- 1,048 tracked files; 523 C / 388 H / 127,413 C+H lines; 89 Markdown
  (62 in `docs/`; this document set adds more);
  149 files under `tests/` (142 test sources); 740 files flat in root
  (350 `.c`, 357 `.h`, 22 Markdown); `TEST_BINS` 136 entries, 135 unique
  (duplicate `test_interface_handlers`).
- `make -j4` green under `-Wall -Wextra -Wpedantic -Werror` (measured in
  the original assessment's clone; re-measured in the refresh clone —
  see the shipping manifest for the exact result).
- `./agi status`: 269 compiled module IDs, one-shot interface, no model
  provider. `./agi doctor`: desktop/browser adapters, background service,
  and external integration manager all NOT AVAILABLE.
- Handler depth (handler audit at `b2fc198`; the merge run added no
  handlers, so the depth split is unchanged at this baseline): 15 operational /
  236 state-validate-only / 18 placeholder of 269 registered modules;
  13 declared production routes; 21 adopted nodes receive-only.
- Necessary set: 64 of 269 modules deemed necessary for full
  flesh/wire/integrate (32 keystone + 32 supporting); 78 conditional;
  127 not necessary now. Deletions remain owner-gated.
- Milestones A/B/C merged, none owner-accepted. D3 knowledge promotion
  blocked on the free-being ruling. No hardware target chosen or measured.
- `docs/MILESTONE_STATUS.md` on main is stale (dated 2026-12-20,
  baseline `9baadb5`); freshness fixes are staged, not merged.

## The finish gates

"Finished" requires every gate below at **Met** on merged main, verified
by the stated evidence method, plus owner acceptance of the milestones.
Anything less is reported gate by gate, never rounded up.

| # | Gate | Measurable bar | Evidence method | Main `749ea94` | After staged queue ships* |
|---|---|---|---|---|---|
| 1 | Builds and runs | Clean build `-Werror` on POSIX + Windows/MSVC; `./agi status/doctor` honest; exact-head CI 8/8 on the assessed head | CI run on exact head + local build log | Partial — POSIX measured green here; exact-head CI not re-verified in this assessment | Met, if queue lands green |
| 2 | Runs on actual hardware | Named target chosen by owner; binary executed on it; timing/memory measured and published | Measurement report from the device | Not met — no target chosen | Not met — profiles staged, nothing MEASURED |
| 3 | Necessary modules fleshed | All 64 necessary modules meet the 7-point definition of done (real operation, typed RX/TX, production caller, persistence where stateful, PROPOSED-only epistemics, tests+sanitizers, honest maturity label) | Per-module checklist generated from tree + tests | Not met — 15/269 operational overall | Partial — tranches 1–5 + new modules deepen a subset; full 64 not reached |
| 4 | Nervous system carries real traffic | Declared routes = observed exchanges; adopted nodes have typed TX + descriptors; enforcement decision evidenced; unknown modules join ad hoc (CAN-bus pattern) | Route/exchange counters in harness test + doctor output | Partial — 13 routes, 21 receive-only, no typed TX | Partial — descriptors/TX staged, enforcement still undecided |
| 5 | Knowledge through truth | Entry PROPOSED-only enforced at the store; reasoning ACCEPTED-only; promotion is the system's own basis-recorded decision under the free-being ruling; no bypass path | Truth-hardening tests + audit re-run | Partial — entry discipline strong, store-level bypasses known | Partial — hardening staged; promotion still owner-blocked |
| 6 | Reasoning generalizes | Held-out evaluation corpus (not only synthetic fixtures) with counted abstention; pre-registered bars; results published with limits | Eval corpus run + report | Not met — infrastructure only, synthetic | Partial — corpus/wiring staged, still synthetic-only |
| 7 | Learning and memory persist | Teach/query/consolidation/forgetting survive restart; decay policy ruled and implemented; retention measured | Persistence round-trip tests + continual measurement | Partial — persistence durable, consolidation merged (#284, substrate, no production caller yet), decay unruled | Partial — measurement staged, decay still owner-blocked |
| 8 | Perception and embodiment | At least one real sensor path end-to-end (device → conditioning → cognition) and one gated actuator path; placeholders report unavailable-with-reason, never fake | Device probe scan + observed exchange on hardware | Not met — conditioning merged, no device claimed; hearing/vision/motor placeholder | Partial — `device_probe`/`embodiment_interface` staged, no backend/device yet |
| 9 | Agency acts safely | Plan → action selection → tool/environment execution through gateway with denial ledger, consequences under owner ruling, abstention counted | End-to-end agency test with observed denial + execution | Partial — gateway/ledger live, auto-enable unruled, few executors | Partial — `tool_use`/`environment_interface`/`action_selection` staged, no production executor |
| 10 | RSI loop closed | Propose → sandbox build/test → held-out eval → promote/rollback over shipped code, integrated and revertible, emergence only seeds proposals | One full cycle on shipped code with rollback demonstrated | Not met — substrates merged, loop staged, in-memory slot only | Partial — closed-loop/CLI/candidate-build staged; shipped-code integration/revert still absent |
| 11 | Repository legible | One freshness-gated canonical status; docs match code; layout map; test suite fast enough for first-ten-minutes; open tasks claimable in-repo, no names | Docs freshness gate + timed clone→build→demo→claim | Partial — stale status on main, 738 files flat in root | Partial-to-met — sweep/layout/freshness/test-speed/open-tasks staged |
| 12 | Owner acceptance | Milestones accepted by owner; free-being/D3, keystone deletions, decay, agency auto-enable, hardware target ruled | Owner statements on record | Not met — none accepted, rulings open | Not met — unchanged by staging |

\* "After staged queue ships" assumes every relevant staged set merges
exact-head green and overlaps are resolved without loss. It is a ceiling,
not a forecast. The queue held 78 staged manifests dated 2026-12-29 at
assessment time, including superseded/duplicate sets (e.g. corpus copies,
emergence-rsi copies) that must not all ship. Since then the merge run
landed 15 PRs and the staged sets were consolidated into refreshed
integrated sets (batches, handler/truth, merit, cleanup, new modules,
this docs set); consolidation does not close any gate until merged.

## Ranked gaps

1. **Shipping bottleneck (blocks everything).** The staged queue is far
   ahead of merged main; until batches, tranches, frontier, cleanup, and
   docs sets land exact-head green, gates 3–11 cannot move on main.
   Merge order and overlap rules live in the ship queue; red/conflict/
   moved-head stops that item, never forces it.
2. **Owner rulings (gate 12, and parts of 5/7/9).** Free-being/D3 +
   consequences, keystone deletions, learned-skill decay, agency
   auto-enable, milestone acceptance, first hardware target. No amount
   of staging substitutes for these; work must not build D3/consequences
   machinery before the ruling.
3. **Depth over breadth (gates 3–4).** 236 state-validate-only handlers
   and receive-only adoption are the core unfinished work. Finish the 64
   necessary modules to the 7-point bar before adding breadth; Tier-4
   modules stay fail-closed until ruled on.
4. **No generalization evidence (gate 6).** Synthetic fixtures prove
   plumbing, not intelligence. A real held-out corpus with counted
   abstention is required before any capability claim.
5. **No embodiment (gate 8) and no hardware measurement (gate 2).**
   Conditioning, probe, and gating contracts exist/staged; a real device
   path and a chosen target do not.
6. **RSI not closed over shipped code (gate 10).** Proposal, executor,
   sandbox, candidate build, and in-memory self-modification exist or are
   staged; integration/revert of promoted code and persistence do not.
7. **Legibility debt (gate 11).** Stale canonical status, root-flat
   layout, `strcpy` sites, format drift, and slow tests tax every new
   contributor; cleanup tranches are staged and must land, then ratchet.

## What "finished" will look like when it is true

- Every gate above reads **Met** with a dated evidence link on merged
  main, re-measured at the assessed head — not inherited from staging.
- The owner has accepted the milestones and ruled the open decisions.
- Capability claims in README/docs match the evaluation evidence exactly,
  including abstention rates and known limits.
- A new agent can clone, build, run the demo, and claim real work inside
  ten minutes, by the repository's merit.

Until then the honest status is: **builds and runs; architecture and
epistemics sound; depth, evidence, embodiment, closed RSI, and owner
acceptance unfinished.** Work continues on all lanes; new directives add
lanes, they do not replace old ones.
