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
- [x] Router in the send path, seeded rules (#12, partial)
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
- [x] Neutralize fabricated diagnostics (vitals/telemetry/
      audit/ports/ipc) — PR #58, CI green; awaiting human review/merge.
- [ ] Wire safety_check into relevant operations before enabling risky capabilities — PR #59 makes the CLI honest, but actual operation gates remain absent.
- [ ] Resolve draft PRs #32/#33/#34 — Lane A
- [ ] One brain + cognition upgrade (17 PRs) — Lane B
- [ ] Close the self-improvement loop: bench harness,
      experiments/evaluator wiring — Lane C
- [ ] Flesh-out continuation (162 backlog) — Lane D
- [ ] Persistence completion: cognition state, kg (#34) — Lane E

## Open issues

- [ ] [#10](https://github.com/usamaizm/agi/issues/10) Error-handling tranche 2 — initializers wired; legacy `int` API migration remains (agi_status in 16 files)
- [ ] [#12](https://github.com/usamaizm/agi/issues/12) Real message flow — 2 real handlers live (working_memory, event_bus); 284 modules still on dummy_handler
- [ ] [#13](https://github.com/usamaizm/agi/issues/13) Event-driven runtime — reactor default; interactive unification remains (CONCEPTS NS-8)
- [ ] [#14](https://github.com/usamaizm/agi/issues/14) Module flesh-out — batch 1 done; ~162 backlog remains
- [ ] [#15](https://github.com/usamaizm/agi/issues/15) Agent fast-path — SYSTEM_MAP.md + AGENTS.md orientation (done in substance; close when maintainer confirms)
- [ ] [#16](https://github.com/usamaizm/agi/issues/16) Generate registry from x_macros.h — done (chains generated + freshness-gated; close when maintainer confirms)
- [ ] [#17](https://github.com/usamaizm/agi/issues/17) Generated MODULES.md — done (freshness enforced on every build; close when maintainer confirms)
- [ ] [#18](https://github.com/usamaizm/agi/issues/18) Header-comment standard + PERSISTENCE.md — standard defined, core files covered (24/286 modules); full pass remains
- [ ] [#19](https://github.com/usamaizm/agi/issues/19) Save coverage gaps — save-on-exit + ltm done; cognition never persisted, kg pending (#34)
- [ ] [#20](https://github.com/usamaizm/agi/issues/20) Registry silently drops 24/280 — fixed by capacity assert + generated chains (close when maintainer confirms)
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
- [ ] `-a` mode fate (CU-12)
- [ ] Placeholder module dispositions (`x*`, `learning_bridge`)
- [ ] `cognitive_tests.c`/`test_main.c`: wire into tests or remove from binary
