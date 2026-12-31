# State of the system — measured, not claimed

> Snapshot: 2026-12-30, main `0c705b7` (#311 merit/docs refresh)
> plus this integrated mega-refresh tree (handlers/frontier, batches
> 1–5, cleanup/new modules/stock TX, and the consolidate/predict,
> kb-persistence, action-gates, sensor-grounding, eval-families,
> homeostasis-feeding, and active-experiment caller lanes). Every number below was measured
> in this tree or is labelled with its source audit.
> This page exists so a new contributor — human or agent — can tell
> what works, what is staged, and what is blocked without reading the
> whole tree. It makes no AGI claim: the system builds and runs, and
> is not finished AGI.

## Measured counts (integrated tree on `0c705b7`)

| Quantity | Value | How measured |
|---|---:|---|
| Tracked files | 1,331 | `git ls-files` |
| C source files | 657 (411 at repo root) | `git ls-files '*.c'` |
| Header files | 451 (418 at repo root) | `git ls-files '*.h'` |
| Lines of C + headers | 172,480 | `wc -l` over tracked `.c`/`.h` |
| Markdown files | 161 (134 under `docs/`) | `git ls-files '*.md'` |
| Test source files | 213 under `tests/` (211 `test_*.c`) | `git ls-files 'tests/*.c'` |
| Test binaries in `TEST_BINS` | 206 entries, 206 unique | `Makefile` (duplicate removed; bench harness included) |
| Registered modules | 281 | `MODULES.md`; `./agi status` prints 281 compiled module IDs |
| Necessary nodes adopted on `node_bus` | 64, generated descriptors + typed TX telemetry | RX `0x10000`–`0x1003f`, TX `0x11000`–`0x1103f`; no enforcement flip |
| Declared production routes | 17 | `harness.c` route table |
| Build | `make -j4` green, `-Wshadow -Wconversion -Wformat=2 -Werror` + gates | integrated tree, 2026-12-30 |
| `./agi status` | exit 0, read-only, no REPL | same clone |

Module count is inherited stock, not a design constant: membership is
dynamic by design (see [Interconnect architecture](INTERCONNECT_ARCHITECTURE.md)).

## Handler depth — the honest picture

All 281 registered modules have a dedicated fail-closed handler; none
is left on the dummy fallback after harness wiring. That is wiring
completeness, not capability completeness. The depth split below is the
2026-12-29 handler audit at `b2fc198` (269 modules); handler tranches
1–9 and twelve new necessary modules have since deepened a subset, so
the split is a dated floor, not a current census:

| Handler class | Count | Meaning |
|---|---:|---|
| Real / operational | 15 | Performs a domain operation |
| State/validate-only | 236 | Validates and/or records caller-asserted state (16 validate-only, 220 state-record/report-sync) |
| Placeholder capability | 18 | Handler exists; the named external capability has no backend |

Handler contracts are now declared and freshness-gated for all 281
modules (`build_support/handler_contracts.json`): command=68,
notify=269, response-reply=25, timer=2, observation=1, broadcast=1,
error=1. Deepening state/validate-only handlers into real behavior
remains the largest depth work. Module maturity is a different axis
(22 supported / 240 experimental / 18 placeholder / 1 optional; see
[Module maturity](../MODULE_MATURITY.md)).

## What works on main today

- **One-shot CLI.** One `agi` root, registry subcommands, no
  interactive REPL. Plain `agi` / `agi status` is honest read-only
  status; `agi doctor`, `agi self`, `agi goals`, `agi rsi`,
  `agi platonic check` and the teach/query/perceive/plan family run
  and exit. Desktop/background modes are refused until a real adapter
  exists — no fake window.
- **Nervous system.** Event-driven message fabric with an
  io→cognition route, multi-hop ACCEPTED-only reasoning consult with a
  production caller, plan persistence, goal records, gateway denial
  ledger, and explicit deny-drop pre-enqueue (default-deny not
  flipped; no production deny rules yet).
- **CAN-bus plug-and-play.** `node_bus`: runtime self-describing
  descriptors, dynamic registration/discovery/unregister, message-ID
  arbitration, fail-closed admission, descriptor route learning, one
  legacy bridge module (ISA/SCSI/serial/PS/2/PATA/SATA; hardware
  transports fail closed, no hardware claim). All 64 necessary modules
  are adopted with generated descriptors and typed TX telemetry
  observed in the reactor/kernel loop; enforcement is not flipped.
- **Knowledge.** Knowledge-graph core in the shipped binary;
  `teach:`, legacy imports and runtime `kg_add` enter **PROPOSED
  only**; reasoning consult reads **ACCEPTED only**. Unified knowledge
  base (`self_map` / `self_model` / `world_model`) with a production
  `agi self` caller; the base is rebuilt per invocation, world facts
  are not persisted there yet.
- **Memory consolidation.** Deterministic episodic-to-semantic
  consolidation merged (#284): corroborated clusters become PROPOSED
  candidates, forgetting leaves tombstones. No production caller yet.
- **Cognition scoring.** World-model causal predictions scored once
  with mean Brier and calibration integrity (#285); fail-closed
  hardening across reasoning, sensors, inference, planning, knowledge
  assertions, and learning persistence/recall (#286–#300 run, #288
  closed superseded by #289).
- **Memory and persistence.** Durable writes (temp + fsync + rename +
  parent-dir fsync), SHA-256 snapshot digest verified on load,
  automatic rollback from digest-verified snapshots only, forgetting
  and consolidation primitives. Security hardening: exclusive `0600`
  private temps, 1 MiB load bound, trailing-byte rejection,
  constant-time digest compare.
- **Perception.** Sensor conditioning pipeline: finite check →
  calibration → optional range → optional median-of-3, fail-closed
  counted rejects, never clamped. Caller-configured only; no device
  is claimed.
- **Spatial mapping and assembly.** Morton-keyed 3D grid with
  log-odds occupancy (unknown ≠ free) plus a barycentric layer — no
  production caller yet. Self-assembly bonds: provisional bonds carry
  no authority, STABLE needs ≥2 independent evidence classes, exact
  yield accounting; harness caller feeds declared routes.
- **Dynamic loading.** ABI v1 `dlopen`/`LoadLibrary`, explicit path,
  fail-closed, max 16 modules. Not a sandbox and not authentication:
  loading executes library code with full process privileges. No
  auto-load, no production caller.
- **Evaluation.** Combined synthetic + public-domain corpus (56 cases,
  32 held-out), sealed split, counted abstention, `agi eval run`
  production caller whose reasoning provider answers ACCEPTED-only and
  otherwise abstains (answered=0/abstained=32 on the current store).
  No generalization claim (Milestone F not accepted).

## RSI and emergence — truth table

| Piece | State | Honest limit |
|---|---|---|
| RSI game plan | In repo ([RSI game plan](RSI_GAMEPLAN.md)) | Design, not a capability |
| Proposal-loop substrate | Merged | Immutable bar, digest-bound, abstentions counted; executes nothing by itself |
| Executor | Merged | Digest-bound callbacks, held-out scoring; callback isolation only |
| OS sandbox | Merged ([OS sandbox](OS_SANDBOX.md)) | POSIX subprocess, argv-only, rlimits, group timeout kill; **not** a filesystem/network jail; Windows unavailable |
| Bounded self-modification | Merged | In-memory integer slots only; no persistence, no shipped-code change |
| `agi rsi` caller | Merged | Record-keeping only; executes/integrates nothing |
| Closed loop (propose→sandbox→held-out→promote→apply→regression rollback) | In this tree, `agi rsi cycle` caller | Bounded in-memory slot; candidate source builds in sandbox but is never executed/integrated; no shipped-code change |
| Emergence probe (percolation, continuous + threshold twin, shuffled null) | In this tree | Synthetic fixture only; candidate signal |
| Emergence → RSI seeding | In this tree, caller + real population | Emergence may seed a proposal, never bypass sandbox/held-out gates; no emergence claim |

There is no shipped-code self-modification and no knowledge
self-promotion on main. Knowledge promotion (PROPOSED → ACCEPTED) is
the system's own decision under rules the owner has not yet ruled on;
no promotion machinery is built or enabled, and the
[promotion evidence contract](PROMOTION_EVIDENCE_CONTRACT.md) is
itself still PROPOSED.

## Knowledge through truth — audit result

Entry discipline is strong: every production write path enters
PROPOSED, and reasoning reads ACCEPTED only, so asserted material is
not used as knowledge. Known weaknesses (truth audit, 2026-12-29):
store-level hardening is in this tree: `kg_assert_add` forces
PROPOSED (v2 loader restore excepted), `set_status` to ACCEPTED fails
closed pending the free-being ruling, status-aware query, and codegen
abstains on PROPOSED-only hits. The `Assertion` record still has no
basis field; promotion machinery remains unbuilt and owner-blocked.

## Integrated in this tree, pending exact-head CI

This refresh integrates the handler/frontier, batch 1–5, and
cleanup/new-module/stock-TX sets onto `0c705b7`. Until it merges on
exact-head green CI it is staged, not shipped. Still separate:
Ethernet authenticated discovery (loopback test needs CI) and the
held PRs #301/#303/#304/#305/#307 (real bugs/overlap, not merged).

Many substrates still lack production callers. Do not claim
integrated behavior from a substrate.

## Blocked on owner ruling (not claimable)

- Free-being framing of promotion and the consequences module —
  nothing built or enabled until ruled.
- Keystone module deletions (audit is evidence, not permission).
- Milestone acceptance A–F (implementation merged ≠ accepted).
- Learned-skill decay/protection, agency auto-enable and abstention
  sampling.
- First hardware target — nothing is measured on target hardware yet;
  PCIe/CXL/UCIe paths are unavailable, not simulated-as-real.
- Ethernet production scope/discovery/auth and coherency model.

## Module map (where things live)

| Layer | Representative files | Notes |
|---|---|---|
| Entry / CLI | `main.c`, `app_cli.c`, `production_callers.c` | One-shot verbs; honest status |
| Kernel / fabric | `kernel.c`, `bus.c`, `router.c`, `scheduler.c`, `reactor.c`, `event_bus.c` | Message routing, arbitration |
| Node bus | `node_bus.c`, `harness.c`, `module_registry.c` | CAN-bus pattern, 64 adopted necessary nodes, 17 routes |
| Interconnect | `interconnect*.c`, `ethernet_udp.c`, `dynload.c` | Standards fabric; legacy via one bridge |
| Cognition | `cognition.c`, `reasoning.c`, `attention.c`, `working_memory.c` | Observation handling, ACCEPTED-only consult |
| Knowledge | `knowledge_graph.c`, `knowledge.c`, `knowledge_base.c`, `semantic_web.c`, `inference.c` | PROPOSED entry; self/world model |
| Memory | `memory.c`, `episodic_memory.c`, `semantic_memory.c`, `consolidation.c`, `state_manager.c` | Persistence, digest, rollback |
| Goals / planning / agency | `goal*.c`, `planning*.c`, `action_gateway.c` | Denial ledger; offer-only planning caller |
| RSI | `rsi_loop.c`, `rsi_exec.c`, `rsi_selfmod.c`, `os_sandbox.c` | See truth table above |
| Perception / spatial | `sensors.c`, `spatial_map.c`, `assembly.c`, `platonic.c` | Conditioning; grid; bonds; alignment check |
| Registered modules | 281 `*_handle_message` handlers | Contracts gated 281/281; depth split dated 2026-12-29 audit |

Start points: [Agent guide](AGENT_GUIDE.md) for navigation,
[Agent onboarding](AGENT_ONBOARDING.md) for lane claims,
[Build and testing](BUILD_AND_TESTING.md) for verification,
[Milestone status](MILESTONE_STATUS.md) for milestone evidence (its
snapshot predates this page), [Module index](../MODULES.md) for the
registered inventory.

## How to verify any claim on this page

```sh
make -j4            # -Werror -Wpedantic build
./agi status        # read-only status, module count
make test           # full test suite (CI is the merge verifier)
python3 build_support/check_markdown_links.py
```

Merge bar: exact-head CI green or no merge; capability claims must
match implementation; authorship is never guessed.
