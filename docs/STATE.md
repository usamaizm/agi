# State of the system — measured, not claimed

> Snapshot: 2026-12-30, main `749ea94` (`fix(learning): prevent
> counter overflow in scored outcome encoding (#310)`). Every number below was measured in a
> fresh clone at that commit or is labelled with its source audit.
> This page exists so a new contributor — human or agent — can tell
> what works, what is staged, and what is blocked without reading the
> whole tree. It makes no AGI claim: the system builds and runs, and
> is not finished AGI.

## Measured counts (main `749ea94`)

| Quantity | Value | How measured |
|---|---:|---|
| Tracked files | 1,048 | `git ls-files` |
| C source files | 523 (350 at repo root) | `git ls-files '*.c'` |
| Header files | 388 (357 at repo root) | `git ls-files '*.h'` |
| Lines of C + headers | 127,413 | `wc -l` over tracked `.c`/`.h` |
| Markdown files | 89 (62 under `docs/`) | `git ls-files '*.md'` |
| Test source files | 142 under `tests/` (140 `test_*.c`) | `git ls-files 'tests/*.c'` |
| Test binaries in `TEST_BINS` | 136 entries, 135 unique at baseline (137/136 with this set's bench harness) | `Makefile` (one duplicate entry, known) |
| Registered stock modules | 269 | `MODULES.md`; `./agi status` prints 269 compiled module IDs |
| Stock nodes adopted on `node_bus` | 21, receive-only | `harness.c` adoption table, RX IDs `0x10000`–`0x10014` |
| Declared production routes | 13 | `harness.c` route table |
| Build | `make -j4` green, `-Werror -Wpedantic` | fresh clone at `749ea94`, 2026-12-30 |
| `./agi status` | exit 0, read-only, no REPL | same clone |

Module count is inherited stock, not a design constant: membership is
dynamic by design (see [Interconnect architecture](INTERCONNECT_ARCHITECTURE.md)).

## Handler depth — the honest picture

All 269 registered modules have a dedicated fail-closed handler; none
is left on the dummy fallback after harness wiring. That is wiring
completeness, not capability completeness (handler audit, 2026-12-29,
static inspection at `b2fc198`; handler classes unchanged by the #284–#299 merge run):

| Handler class | Count | Meaning |
|---|---:|---|
| Real / operational | 15 | Performs a domain operation |
| State/validate-only | 236 | Validates and/or records caller-asserted state (16 validate-only, 220 state-record/report-sync) |
| Placeholder capability | 18 | Handler exists; the named external capability has no backend |

181 of 269 handlers ingest a `*ReportMsg`; 264 accept only
`MSG_NOTIFY`. There is no general command/query/reply handler contract
yet. Deepening these handlers — not adding modules — is the largest
remaining depth work. Module maturity is a different axis
(18 supported / 232 experimental / 18 placeholder / 1 optional; see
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
  transports fail closed, no hardware claim). 21 stock modules are
  adopted receive-only; typed transmit and enforcement are not live.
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
- **Evaluation infrastructure.** Split labels, counted abstention,
  held-out ranking metrics. Infrastructure only: no adjudicated
  corpus, no generalization claim (Milestone F not accepted).

## RSI and emergence — truth table

| Piece | State | Honest limit |
|---|---|---|
| RSI game plan | In repo ([RSI game plan](RSI_GAMEPLAN.md)) | Design, not a capability |
| Proposal-loop substrate | Merged | Immutable bar, digest-bound, abstentions counted; executes nothing by itself |
| Executor | Merged | Digest-bound callbacks, held-out scoring; callback isolation only |
| OS sandbox | Merged ([OS sandbox](OS_SANDBOX.md)) | POSIX subprocess, argv-only, rlimits, group timeout kill; **not** a filesystem/network jail; Windows unavailable |
| Bounded self-modification | Merged | In-memory integer slots only; no persistence, no shipped-code change |
| `agi rsi` caller | Merged | Record-keeping only; executes/integrates nothing |
| Closed loop (propose→sandbox→held-out→promote→apply→regression rollback) | **Staged, not merged** | Bounded in-memory slot; candidate source is not built; no CLI caller on main |
| Emergence probe (percolation, continuous + threshold twin, shuffled null) | **Staged, not merged** | Synthetic fixture only; candidate signal, no production caller |
| Emergence → RSI seeding | **Staged, not merged** | Caller-supplied gains, not measured capability; emergence may seed a proposal, never bypass sandbox/held-out gates |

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
the store API still *permits* caller-supplied ACCEPTED and
basis-free status changes (no production caller uses either), the
`Assertion` record has no basis field yet, and one legacy query path
is status-blind. Hardening slices are staged; the guarantee should
rest on the store, not caller convention.

## Staged, not merged (2026-12-29)

Verified locally on earlier bases (full build + focused tests), awaiting
the merge pipeline; each still requires exact-head CI green before
merge, and shared files refresh if main moves. Staged is not shipped:

- Five integration batches: knowledge-base caller + hardware profiles
  + emergence-RSI + emergence probe; RSI closed loop + eval corpus
  machinery + eval evolution; code generation + external-agent surface
  + agency health + cognition focus; plan tree + language grounding +
  math bedrock + symmetry/fractals; empathy + observability +
  parallel runtime + collaboration protocol + lane ledger + desktop
  adapter probe.
- Ethernet authenticated discovery (separate; loopback test needs CI).
- Follow-ons: emergence-seed → RSI-loop caller, `agi rsi cycle` CLI,
  first synthetic eval corpus cases, stock generated descriptors with
  typed TX IDs, handler-deepening tranches, truth-hardening,
  truth-hardening follow-ons. The open-task contributor board and
  agent-native discovery surface ship ahead of this page's refresh.

Most staged substrates still lack production callers. Do not claim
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
| Node bus | `node_bus.c`, `harness.c`, `module_registry.c` | CAN-bus pattern, 21 adopted stock nodes, 13 routes |
| Interconnect | `interconnect*.c`, `ethernet_udp.c`, `dynload.c` | Standards fabric; legacy via one bridge |
| Cognition | `cognition.c`, `reasoning.c`, `attention.c`, `working_memory.c` | Observation handling, ACCEPTED-only consult |
| Knowledge | `knowledge_graph.c`, `knowledge.c`, `knowledge_base.c`, `semantic_web.c`, `inference.c` | PROPOSED entry; self/world model |
| Memory | `memory.c`, `episodic_memory.c`, `semantic_memory.c`, `consolidation.c`, `state_manager.c` | Persistence, digest, rollback |
| Goals / planning / agency | `goal*.c`, `planning*.c`, `action_gateway.c` | Denial ledger; offer-only planning caller |
| RSI | `rsi_loop.c`, `rsi_exec.c`, `rsi_selfmod.c`, `os_sandbox.c` | See truth table above |
| Perception / spatial | `sensors.c`, `spatial_map.c`, `assembly.c`, `platonic.c` | Conditioning; grid; bonds; alignment check |
| Stock modules | ~269 registered `*_handle_message` handlers | 15 operational / 236 state-validate / 18 placeholder |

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
