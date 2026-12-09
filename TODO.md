# TODO — at-a-glance mirror

**GitHub issues are the source of truth.** This file is a
readable mirror of the open issues plus the current program;
if the two disagree, the issues win. Update this file when an
issue opens, closes, or changes scope — do not track work here
that has no issue.

Issue links: https://github.com/usamaizm/agi/issues/<number>

## Program (verified 2026-12-08)

- [x] Wire the 6 missing initializers (#10, partial — see below)
- [x] Generate registry chains from x_macros.h (#16)
- [x] First real message path: sensors → working_memory → event_bus/episodic_memory (#12, partial; 3 real handlers, 270 still use the rejecting default)
- [x] Router in the send path, seeded rules (#12, partial)
- [x] Reactor loop as default runtime (#13, core done)
- [x] Plumbing: drop counters, ts_ns, checked allocation,
      logging wiring, nine-store persistence coordinator, save-on-exit + cleanup chain (#19, partial)
- [x] Protocols: taxonomy, request/response, pub/sub bridge
      (docs/PROTOCOLS.md)
- [x] PHY evaluation (docs/PHY_EVALUATION.md)
- [x] Legacy/dummy audit pass (historical 2026-12-05 review; current maturity inventory is MODULE_MATURITY.md)
- [x] Flesh-out batch 1: codegen KG ops, sensor accumulators,
      port_drops_total (#14, partial)
- [x] Concepts discussion (docs/CONCEPTS.md)
- [x] Whole-project assessment + roadmap
      (docs/PROJECT_ASSESSMENT.md)
- [x] Documentation: MODULES.md (#17), PERSISTENCE.md (#18),
      header comments on core files (#18, partial), doc sweep
- [x] Neutralize fabricated diagnostics (vitals/telemetry/audit/ports/ipc); regression coverage in tests/test_truthful_diagnostics.c
- [x] Resolve prior PRs #32/#33/#34: #32/#34 merged; #33 closed without merge; current cognition paths use the module-owned singleton
- [x] Share canonical Cognition state across -i, -a, and think.c; default reactor remains a separate execution path
- [ ] Close the self-improvement loop: bench harness,
      experiments/evaluator wiring — Lane C
- [ ] Module-by-module contract and behavior review; use current generated maturity counts rather than the historical 162-module snapshot
- [x] Persist cognition and knowledge graph through the nine-store coordinator; residual consistency/recovery gaps remain under #19

## Open issues

- [ ] [#10](https://github.com/usamaizm/agi/issues/10) Error-handling tranche 2 — initializers wired; legacy `int` API migration remains (agi_status in 16 files)
- [ ] [#12](https://github.com/usamaizm/agi/issues/12) Real message flow — 3 real handlers live (working_memory, event_bus, episodic_memory); 270 registered modules still use the rejecting default handler
- [ ] [#13](https://github.com/usamaizm/agi/issues/13) Event-driven runtime — reactor default, serial dispatch, no heartbeat; -i/-a/think share Cognition state but -i and default reactor remain separate execution paths
- [ ] [#14](https://github.com/usamaizm/agi/issues/14) Module flesh-out — batch 1 done; current maturity inventory: 18 supported, 236 experimental, 18 placeholder, 1 optional integration
- [ ] [#15](https://github.com/usamaizm/agi/issues/15) Agent fast-path — SYSTEM_MAP.md + AGENTS.md orientation (done in substance; close when maintainer confirms)
- [ ] [#16](https://github.com/usamaizm/agi/issues/16) Generate registry from x_macros.h — done (chains generated + freshness-gated; close when maintainer confirms)
- [ ] [#17](https://github.com/usamaizm/agi/issues/17) Generated MODULES.md — done (freshness enforced on every build; close when maintainer confirms)
- [ ] [#18](https://github.com/usamaizm/agi/issues/18) Header-comment standard + PERSISTENCE.md — standard defined and core APIs documented; per-module documentation coverage has not been re-audited (do not reuse the old 24/286 count)
- [ ] [#19](https://github.com/usamaizm/agi/issues/19) Save coverage gaps — nine stores saved on exit including cognition and knowledge graph; remaining gaps are cross-store consistency, some unversioned formats, LTM reload, calibration, and legacy state
- [ ] [#20](https://github.com/usamaizm/agi/issues/20) Registry capacity — current 273 entries fit the 320-slot kernel/port capacity; compile-time guard and failure reporting exist; PR #106 adds runtime count regression coverage (7/7 CI passed; awaiting merge)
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
