# TODO — at-a-glance mirror

**GitHub issues are the source of truth.** This file is a
readable mirror of the open issues plus the current program;
if the two disagree, the issues win. Update this file when an
issue opens, closes, or changes scope — do not track work here
that has no issue.

Issue links: https://github.com/usamaizm/agi/issues/<number>

## Program (2026-12-06 emergent run + follow-on lanes)

- [x] Wire the 6 missing initializers (#10, partial — see below)
- [x] Generate registry chains from x_macros.h (#16)
- [x] First real message path: sensors → working_memory (#12, partial)
- [x] Router in the send path, rules added lazily on link by `fabric_connect` (#12, partial)
- [x] Reactor loop as default runtime (#13, core done)
- [x] Plumbing: drop counters, ts_ns, checked allocation,
      logging wiring, save-on-exit + cleanup chain (#19, partial)
- [x] Protocols: taxonomy, request/response, pub/sub bridge
      (docs/PROTOCOLS.md)
- [x] PHY evaluation (docs/PHY_EVALUATION.md)
- [x] Legacy/dummy audit pass (report in maintainer workspace;
      dispositions pending — see below)
- [x] Flesh-out batch 1: codegen KG ops, sensor accumulators,
      port_drops_total (#14, partial)
- [x] Concepts discussion (docs/CONCEPTS.md)
- [x] Whole-project assessment + roadmap
      (docs/PROJECT_ASSESSMENT.md)
- [x] Documentation: MODULES.md (#17), PERSISTENCE.md (#18),
      header comments on core files (#18, partial), doc sweep
- [ ] Neutralize fabricated diagnostics (vitals/telemetry/
      audit/ports/ipc) — PROJECT_ASSESSMENT Lane F (named sites
      done; `safety_check` wiring remains)
- [x] Resolve draft PRs #32/#33/#34 — Lane A (#32 and #34 merged;
      #33's observation-lifecycle content landed via #56)
- [ ] One brain + cognition upgrade (17 PRs) — Lane B (one brain
      done via #56; cognition upgrade in progress — see
      docs/COGNITION_UPGRADE.md)
- [ ] Close the self-improvement loop: bench harness,
      experiments/evaluator wiring — Lane C
- [ ] Flesh-out continuation (162 backlog — Dec 5 figure, never
      re-audited) — Lane D
- [ ] Persistence completion — save/load done for all 9 stores
      (#34 merged); durability gaps remain (see #19) — Lane E

## Open issues

- [ ] [#10](https://github.com/usamaizm/agi/issues/10) Error-handling tranche 2 — initializers wired; legacy `int` API migration remains (agi_status in 27 files)
- [ ] [#12](https://github.com/usamaizm/agi/issues/12) Real message flow — 5 real handlers live (working_memory, event_bus, episodic_memory, sensors — Milestone A, PR #113, merged; cognition — Milestone B, PR #117, merged); 268 modules still lack real handlers; the sensors→working_memory path runs in production in reactor mode; the default handler now rejects messages
- [ ] [#13](https://github.com/usamaizm/agi/issues/13) Event-driven runtime — reactor default; interactive unification done via #56 (one Cognition singleton)
- [ ] [#14](https://github.com/usamaizm/agi/issues/14) Module flesh-out — batch 1 done; ~162 backlog remains (Dec 5 figure, never re-audited)
- [ ] [#15](https://github.com/usamaizm/agi/issues/15) Agent fast-path — SYSTEM_MAP.md + AGENTS.md orientation (done in substance; close when maintainer confirms)
- [ ] [#16](https://github.com/usamaizm/agi/issues/16) Generate registry from x_macros.h — done (chains generated + freshness-gated; close when maintainer confirms)
- [ ] [#17](https://github.com/usamaizm/agi/issues/17) Generated MODULES.md — done (freshness enforced on every build; close when maintainer confirms)
- [ ] [#18](https://github.com/usamaizm/agi/issues/18) Header-comment standard + PERSISTENCE.md — standard defined; header coverage thin (16 of 333 `.c` files, 69 of 337 `.h` files, leading-block heuristic); full pass remains
- [ ] [#19](https://github.com/usamaizm/agi/issues/19) Save coverage gaps — save-on-exit + ltm done; cognition and kg both persist now (#34 merged 2026-12-09); durability gaps remain
- [ ] [#20](https://github.com/usamaizm/agi/issues/20) Registry silently drops 24/280 — fixed by capacity assert + generated chains; MOD_COUNT regression test landed via #108, not #106 (close when maintainer confirms)
- [ ] [#21](https://github.com/usamaizm/agi/issues/21) Module review findings record — record; keep open as reference
- [ ] [#22](https://github.com/usamaizm/agi/issues/22) Vision — standing; see docs/CONCEPTS.md §3

## Closed

- [x] #11 Wire the kg_* core into the binary (closed 2026-12-05, PR #30)

## Pending maintainer decisions (from docs/CONCEPTS.md)

- [ ] Reward purpose + transport (NS-6)
- [ ] Inferred-link default strength (NS-9 sub-question)
- [ ] Retraction policy for taught facts (CU-6)
- [ ] Empathy boundary line (CU-7)
- [ ] Measurement sign-off authority (CU-11)
- [ ] `-a` mode fate (CU-12) — moot as framed: `-a` retired by PR #110; ratification pending
- [ ] Placeholder module dispositions (`x*`, `learning_bridge`)
