# System map — how agi actually runs

Read this first. It describes the system as it behaves today, not as the
architecture documents intend it to become. Where the two differ, this file
says so explicitly. Companion docs: [ARCHITECTURE.md](ARCHITECTURE.md)
(intended invariants), [EVALUATION.md](EVALUATION.md) (verified baseline),
[AGENTS.md](AGENTS.md) (workflow + traps), `docs/NERVOUS_SYSTEM.md` and the
cognition upgrade design (planned signaling/thinking architecture — design
only, not implemented).

> **Currency note.** Drafted 2026-12-05; runtime sections (§1–§2) updated
> 2026-12-06 for the emergent coding run (registry generation, first real
> message path, router in the send path, reactor loop as the default).
> File:line citations were verified in the clone; re-verify line numbers
> against current main before relying on them. If a PR changes entry
> points, stores, persistence, or registry mechanics, update this file in
> the same PR.

**Scale:** 318 `.c` + 319 `.h` = 637 source files, all in the repo root
(flat layout). 286 registered module entries (285 unique module files;
`pipe`/`pipes` share `pipes.c`). ~285 `*_module_state()` global
singletons. Test binaries link roughly 20 of 318 files. No `.c` file has
a header comment yet — infer a file's role from its `*State` struct and
its callers, not from its name (names systematically overclaim; see
"Warnings").

---

## 1. Entry points and modes

One `main()` (end of `main.c`), three modes by `argv[1]`. **All modes pay
full startup first** (278-module registration + init, persistence loads,
signal setup) before dispatching.

| Mode | Invocation | What runs | Brain used |
|---|---|---|---|
| Default | `./agi` | `reactor_loop()`: block until a message or timer arrives → drain port queues into handlers → call every module's `run_autonomous` → fire due timers; a 250 ms heartbeat timer bounds housekeeping latency (`reactor.c`, `kernel.c`) | Cognition singleton (#1) via `cognition_run` |
| Interactive | `./agi -i` | Blocking `fgets` REPL (`run_interactive` in `main.c`); the kernel loop never runs; ~25 commands + chat path | Cognition singleton (#1) |
| AGI mode | `./agi -a` | Second independent REPL (`agi.c`, `agi_entry_point`), own command set and signal handlers; ignores the kernel it just initialized | Canonical cognition singleton (shared with `-i` and runtime) |

The runtime, `-i`, `-a`, and `think.c` now share the canonical cognition
singleton exposed by `cognition_module_state()`. A separate legacy
`AGICore` (`core.h`, `static AGICore core` in `main.c`) still backs the
`beliefs`/`drives` commands and has not been migrated into that model.

Dead entry points that look live: `test_main_main()` (`test_main.c`, no
callers, not a test binary) and `register_all_modules()` (`module_server.c`,
no callers — a second dead registration path).

### Startup sequence

`init_run()` (`init.c`) runs five phases; two are print-only:

1. **Bootstrap** — prints only.
2. **Memory** — `context_init()`.
3. **Modules** — `kernel_init()` → `module_registry_register_all()` →
   `scanner_init()` + `scanner_scan_all()` (reads the CWD source tree every
   startup into a 128-file/512-function index whose query APIs have zero
   callers) → `semantic_web_init()` + `ecc_init()` →
   `module_registry_init_all()` (lookup/init chains are generated from
   `x_macros.h` into `module_registry_chains.inc`; freshness is enforced
   at build time) → `inference_init()` + `planning_init()` +
   `meta_init()` (these three are initialized **twice** — once via the
   registry chain, once here) → first-message-path wiring:
   `working_memory`'s real handler is installed, its port is subscribed
   to the `port_queue_depth` and `process_rss_kb` sensors, and the
   router table is seeded (four nervous-system channels +
   sensors→working_memory).
4. **Network** — prints only. No sockets exist anywhere in the tree.
5. **Ready** — prints only.

Back in `main()`: `state_manager_bind()` binds the canonical module-owned
stores, then `state_manager_load()` loads existing memory, working-memory,
episodic, and counterfactual snapshots and initializes long-term memory.
Knowledge and semantic-web loading still happens in their module
initializers. The interactive `save`/`load` commands and normal/`-a`
shutdown all use the state coordinator. Cognition is initialized by the
registry once; entry points no longer create or reset private cognition
instances. The coordinator reports per-store failures but does not provide
a cross-store transaction.

## 2. The real execution paths

### Autonomous loop (default mode)

Event-driven since 2026-12-06 (issue #13). `main` arms a 250 ms
heartbeat timer and calls `reactor_loop()`, which repeats:

1. `kernel_poll_once(timeout)` where `timeout` is the time until the
   next timer deadline (−1 = block until a message arrives):
   - Drain every port queue into each module's `handle_message`. All
     modules still get the registry's `dummy_handler` **except**
     `working_memory`, which has a real handler (see below).
   - Call **all 286** `run_autonomous(state)` in registration order.
     Still no scheduling, priority, or budget: `Module.has_work`
     (`module.h`) exists but is set to `NULL` at creation and never
     consulted; `module_run()` has zero callers.
   - Block on the global condvar for the remainder of the timeout. A
     `port_send` wakes it immediately — reaction latency is no longer
     capped by a 250 ms tick.
2. `timer_fire_due()` — expired timers send `MSG_TIMER` to their ports
   (the heartbeat's `MSG_TIMER` lands on the reactor's own port and is
   absorbed; the wake is the point).

The loop exits on `reactor_request_stop()` or the kernel shutdown flag
(Ctrl+C sets the flag; observed within one heartbeat, ≤250 ms).
`kernel_run()` (the old fixed-250 ms poll loop) remains in `kernel.c`
as the fallback but is no longer called by `main`.

`cognition_run` → `cognition_cycle` still runs on every sweep and
re-perceives `last_observation` — the same string, forever
(`cognition.c`, first stage of `cognition_cycle`). The heartbeat
preserves that cadence; fixing the stale re-perception is cognition
work, not loop work.

### Interactive path (`-i`)

Direct calls only — no ports, no loop. Each input line: `language_run`,
then `cognition_perceive(cog, input)`, then `cognition_cycle(cog)` — which
perceives `last_observation` again internally. **Every chat line is
perceived twice.** Display commands (`stats`, `wm`, `episodic`, …) read
singleton state directly. `stats` shows the cognition singleton;
`microstats` shows kernel counters (including router verdicts).

### Message/port system: first real traffic (2026-12-06)

The port layer is fully implemented and tested (`port.c`: 320 ports,
64-message ring queues, 256-byte messages, per-port mutex+condvar, global
wait handle, lost-wakeup-safe predicate waits). As of the emergent
coding run it carries its first production traffic (issue #12):

- **One fabric.** The kernel polls the same global `PortManager`
  (`get_port_manager()`) that sensors/timer/accumulators send on.
  (Before 2026-12-06 the kernel kept a private manager and every
  production send went to an uninitialized one.)
- **One real receiver.** `working_memory_handle_message` replaces
  `dummy_handler` for `working_memory` (installed via
  `kernel_set_module_handler`): `MSG_NOTIFY` float payloads (sensor
  readings) become chunks named `sensor:<sender-port>`; `MSG_REQUEST`
  string payloads are stored as named chunks; anything else is
  absorbed. Every other module still has `dummy_handler`.
- **Real senders.** `sensors_run` pushes `MSG_NOTIFY` to subscriber
  ports on threshold-crossing change; `init.c` subscribes
  `working_memory` to `port_queue_depth` and `process_rss_kb`.
  `timer_fire_due` sends `MSG_TIMER` (heartbeat + any armed timers).
  Proven end-to-end by `tests/test_message_path.c`.
- **Router in the send path.** Every successful enqueue passes a
  router verdict (port send hook installed by `kernel_init`):
  allowed / undeclared / denied, counted in `KernelStats` and shown
  by `microstats`. During migration all three are delivered
  (NERVOUS_SYSTEM.md §4.6); denials are also logged. The table is
  seeded with the four nervous-system channels +
  sensors→working_memory.
- Most coupling is still direct function calls on `*_module_state()`
  singletons; the message fabric is additive, not yet the primary
  path.

### Reward channel: write-only

`emit_action` / `context_add_reward` / `context_add_penalty` fill a 64-slot
`SystemContext` buffer (`module.c`, `context.c`). The only reader,
`context_get_score`, has zero callers; nothing clears the buffer. After 64
emissions everything is silently dropped. Most modules' `run` functions
exist solely to emit into this unread buffer; several emit on `rand()` coin
flips. "Interaction via reward" is interaction with a write-only sink.

## 3. Stores and who owns them

**11 distinct stores.** Production caller counts (grep-verified, tests
excluded) tell the real story:

| Store | Owner / access | Production callers | Persisted? |
|---|---|---|---|
| `semantic_web` | free-standing global (`semantic_web.c`) | **59** — the de-facto brain; `language_run` learns + generates from it every chat turn | `semantic_web.dat`, rewritten on nearly every mutation |
| `cognition` concepts/relations | canonical singleton (`cognition_module_state()`), shared by runtime, `-i`, `-a`, and `think` | multiple entry points; hub that writes into wm/episodic/memory/counterfactual/attention/ToM singletons | **Not yet** — canonical ownership is fixed, serialization remains open |
| `knowledge` (flat facts) | singleton (`knowledge.c`) | `teach:` writes; ~25 modules read `fact_count` directly | `knowledge.dat` (facts only) |
| `memory` (STM/LTM-tagged items) | singleton (`memory.c`) | 2 — cognition records every event; `recall` fallback | `memory.dat`, transactional load |
| `working_memory`, `episodic_memory` | singletons | 4–5, cognition only | `wm.dat`, `episodes.dat` via `persistence.c` |
| `counterfactual` | singleton | cognition + display | `counterfactuals.dat` via `persistence.c` |
| `kg_*` triple store | plain library (`knowledge_graph.c`, `kg_*` API) | **0** — only `tests/test_knowledge_graph.c` calls it | Escaped TSV, atomic save (tests only) |
| `knowledge_graph_module` | singleton, registered as `"knowledge_graph"` | 0 (registry lookup only) | No |
| `semantic_memory` | singleton | **0** — registered, stays empty forever | No |
| STM/LTM/`resource` cache | free-standing (`short_term_memory.c`, `long_term_memory.c`, `resource.c`) | `ltm_init`/`ltm_save` now called by state manager; `ltm_store` still has no production producer | `ltm.dat` (coordinator writes snapshot; store remains empty unless producers are wired) |
| `AGICore` beliefs/drives | `static` in `main.c` | `beliefs`/`drives` commands | No |

One user utterance still fans out to multiple unconnected stores
(semantic_web, cognition concepts, episodic+memory, and knowledge via
`teach:`), and almost nothing cross-reads: a taught fact is not generally
available to chat generation; a cognition relation is invisible to
knowledge/semantic_web. "Concept" and "relation" are implemented multiple
times with incompatible structs. The divergent `Cognition` instances have
been consolidated, but `AGICore` and several independent knowledge stores
remain separate.

## 4. Registry mechanics

- **Inventory = one X-macro list:** 278 `MODULE_ENTRY(TOKEN, run_fn)` lines
  in `x_macros.h`. The same list generates the `ModuleID` enum, the
  `module_port_names[]` table, and the registration calls. Port name
  strings come from 278 `PORT_*` defines in `module_registry.h`.
- **Capacity:** `MAX_PORTS 320` (`port.h`) — 42 free slots — guarded by a
  compile-time typedef check in `module_registry.c`, and the `REG` macro
  now reports registration failures to stderr (PR #2). Historical note:
  before PR #2 the cap was 256 and registration failure was ignored, so
  **24 of 280 modules silently never registered** (incl. `api`, `config`,
  `alignment`). That specific failure is fixed; the silent-failure mode
  survives in the strcmp chains below.
- **State lookup and init are generated strcmp chains** (since
  2026-12-06, issues #10/#16): `module_registry_lookup_state` and
  `module_registry_init_by_name` live in `module_registry_chains.inc`,
  generated by `build_support/gen_registry_chains.py` from `x_macros.h`
  and verified fresh on every build by `check_source_manifest.py`. All
  286 registered modules have both arms — including the six that were
  silently unwired before (`autonomous`, `complaints`,
  `counter_factual`, `health`, `theory_of_mind`, `working_memory`).
  Seven modules have irregular accessor names, pinned in the
  generator's `OVERRIDES` table. Adding a module no longer needs
  hand-edited chains; see the add-a-module checklist in `AGENTS.md`.
- **Two module systems share vocabulary:** `MicrokernelModule`
  (`handle_message`/`run_autonomous`/`state` — what the loop runs) vs
  `Module` (`init`/`run`/`cleanup`/`has_work` — what `xxx_module()`
  returns). The `run` pointer inside `Module` is never invoked by the
  runtime. `module_registry.c` includes all ~284 module headers, so header
  macro pollution (generic typedefs like `Token`/`Container`, `CLAMP`,
  `likely`/`unlikely`) is live in that translation unit.

## 5. Persistence files

All paths are CWD-relative. `state_manager.c` is the application lifecycle
coordinator. It binds canonical module-owned state and coordinates seven
stores: knowledge, memory, working memory, episodic memory, counterfactual
memory, semantic web, and long-term resource memory. Startup distinguishes
missing first-run files from load failures; explicit `save`/`load` and
shutdown use the same coordinator. Cognition state is not yet serialized,
and the coordinator is best-effort rather than an atomic transaction across
stores.

| File | Format | Written when | Checked? |
|---|---|---|---|
| `knowledge.dat` | Text, count + facts (patterns/associations/inferences dropped) | Every 10th add, cleanup (dead), `save` | Yes |
| `memory.dat` | Text header + length-prefixed items | `save` only | Yes — transactional load (candidate-swap) |
| `wm.dat`, `episodes.dat`, `counterfactuals.dat` | Pipe-delimited text (`persistence.c`) | `save` only | **No** — unchecked writes; a `\|` in content corrupts records |
| `semantic_web.dat` | Pipe-delimited text, edges as raw array indices | **On nearly every mutation** (whole-file rewrite) | **No** — void return, silent fopen failure |
| `ltm.dat` | Raw binary, native-endian | `state_manager_save()`; loaded once by `state_manager_load()` | No — legacy format and writer are not atomic |
| kg path (caller-supplied) | Escaped TSV, `# AGI-KG 1` header | Tests only | **Yes — atomic mkstemp+fsync+rename, rollback load (the gold standard)** |
| `agi_backup.dat` | Header only | Periodic | Decorative — `backup_restore` is a stub; contains no store data |
| `agi.conf` | key=value | On demand | No |

Traps: the seven-store coordinator does not imply a shared file format or
cross-store atomicity. The memory loader validates into a candidate before
replacing live state, but its writer still truncates in place (tracked in PR
#40). The `kg_*` triple-store writer is the stronger atomic-write example;
the working, episodic, counterfactual, knowledge, semantic-web, and
long-term-memory formats still need consistent versioning, strict validation,
and atomic replacement. "I saved but it forgot" remains a structural risk
until those contracts converge.

## 6. Where do I change X?

| Task | Files |
|---|---|
| Add an interactive command | `run_interactive` in `main.c`: add a `strcmp(io->input, …)` arm **and** a line in the `help` text. Display commands read `*_module_state()` directly. |
| Change chat responses | `language.c` (response cascade: taught rule → model provider → semantic web → semantics → fallback), then the fallback chain in `main.c` (hypothesis/goal/relation/concept strings). |
| Change `teach:` / `know` | `main.c` teach handler (stores the complete `x = y` rule via `knowledge_add`) + `knowledge.c`. Taught rules are exact-match lookups, not learning. |
| Change cognition behavior | `cognition.c` (9-stage `cognition_cycle`: perceive → learn → WM → episodic → curiosity → reason/counterfactual → goal → plan → act). Remember there are 3 Cognition instances + `AGICore`; satellite writes go to wm/episodic/memory/counterfactual/attention/ToM singletons. |
| Add a module | 6–7 files — follow the checklist in `AGENTS.md` exactly. Missing the two strcmp arms fails silently. |
| Add/remove/rename a `.c` file | `build_support/sources.txt` **and** `build_support/sources.mk` must agree with each other and with the root `*.c` set, or `make` fails at the manifest gate (`build_support/check_source_manifest.py`). |
| Change a save format | The owning store file (`knowledge.c`, `memory.c`, `persistence.c`, `semantic_web.c`, `knowledge_graph.c`) + update the table in §5 of this file. Prefer the kg pattern (escaped, validated, atomic). |
| Wire a store into the live path | Check the caller-count table in §3 first — if it says 0, you are wiring dead code; say so in the PR. `kg_*` wiring is tracked as its own issue. |
| Change port/transport behavior | `port.c`/`port.h` (queues, waits, send hook) and `kernel.c` (dispatch, router hook). Production traffic exists (sensors→working_memory, timers); verify with `tests/test_runtime.c`, `tests/test_kernel.c`, `tests/test_message_path.c`. |
| Add a test | New file in `tests/`, a build rule + `TEST_BINS` entry in `Makefile`, run line in the `test` target. Assert-based, in the style of `tests/test_knowledge_graph.c`. |
| Change build flags / CI | `Makefile` (one-shot compile of all sources; no incremental build) and `.github/workflows/ci.yml` (3 jobs: build-and-test incl. scripted interactive exercise, sanitizers, windows-msvc build-only). |
| Understand a module's real status | The 2026-12-05 module review verdicts (25 sound / 95 needs-work / 29 rewrite / 162 dead-or-dummy) — summarized in `EVALUATION.md`; per-module detail in the review's group files. Do not trust the module's name. |

## 7. Warnings — read before trusting anything

- **The documented architecture is inert.** Microkernel + ports + message
  passing + reward feedback + module manifests: none of it carries
  traffic. 278/278 modules share `dummy_handler`; 0 production senders;
  reward buffer has 0 readers; `schemas/*.json` are consumed by **no code**
  (CI only syntax-checks them — see `.github/workflows/ci.yml`);
  `module_manifest.c` is an unvalidated string table. Real coupling is
  direct calls on ~280 global singletons. Do not go looking for message
  flows, manifests, or feedback loops that don't exist.
- **`knowledge_graph` ≠ `kg_*`.** The registry name `"knowledge_graph"`
  (`knowledge_graph_module`) is an unpersisted, uncalled store. The tested
  core is the `kg_*` API in `knowledge_graph.c` (`kg_init`/`kg_load`/
  `kg_save`/`kg_add`/`kg_query`/`kg_cleanup`) — which has **zero production
  callers**. This is the single most dangerous naming trap in the tree.
- **One canonical Cognition instance** is now shared by the runtime,
  `-i`, `-a`, and `think`. `AGICore` remains a separate legacy beliefs /
  drives model; cognition state is not yet persisted.
- **Registered ≠ running, saved ≠ persisted, initialized ≠ initialized
  once.** Registry chains are generated and the six missing state/init
  integrations are merged. Some initialization duplication remains
  (inference/planning/meta); the state coordinator covers seven stores but
  is not transactional, and cognition itself is not yet persisted.
- **Name collisions:** 52 singular/plural pairs (`X.c`/`Xs.c`) = 104 files
  (33% of the tree), each pair two separately-registered modules with no
  reliable instance/collection split. Worst traps: `port` (real transport)
  vs `ports` (stub); `module` (core infrastructure) vs `modules`
  (registry module); STM/LTM means two things (enum tags in `memory.c` vs
  the `short/long_term_memory.c` files); 7 C-keyword filenames (`int.c`,
  `const.c`, `struct.c`, `void.c`, `enum.c`, `switch.c`, `restrict.c`).
  Roughly half the tree belongs to some name cluster — every "where is X?"
  has 3–7 candidate answers.
- **Tests cover only the supported core** (see §8). `cognitive_tests.c` and
  `test_main.c` look like tests but are compiled into the `agi` binary and
  never run by `make test` (`cognitive_tests` runs only via the
  interactive `run_tests` command). Do not mistake them for coverage.
- **Diagnostics fabricate values** in places: `rand()`-based cpu_load
  (`vitals`), "temperature" relabeled from brain activity, an audit log
  whose only behavior is emitting random rewards, perception modules that
  are `rand()` (vision/hearing/sensors read no device, file, or socket).
  Safety/ethics gates (`safety_check`, `ethics_evaluate`, …) have zero
  callers; nothing enforces them. Verify any number before citing it.
- **Module names overclaim** against `AGENTS.md`'s own rule:
  `consciousness`, `ethics`, `safety`, `backup`, `recall`, `network`,
  `health` compute counters, substring matches, or nothing. The maintainer's
  direction is to flesh the 162 dead/dummy modules out into working cells,
  not delete them yet — treat the verdict table as a worklist, not a
  deletion list.

## 8. Build and test — commands and what they actually cover

```sh
make        # manifest check, then ONE-SHOT compile of all 310 .c files
make test   # 7 assert-based binaries (see below)
make clean  # removes binary, test binaries, and SOME state files (not semantic_web.dat)
./agi -i    # interactive REPL
./agi       # event-driven reactor loop (Ctrl+C to stop)
./agi -a    # AGI-mode REPL (separate brain — see §1)
build.bat   # Windows/MSVC build (build only; CI runs no tests on Windows)
```

- **Build:** `make` first runs `build_support/check_source_manifest.py`
  (requires `sources.txt` + `sources.mk` to agree with each other and with
  the root `*.c` set), then compiles **all** sources in one invocation —
  no object files, no incremental build; every build recompiles
  everything. Warning-free at `-Wall -Wextra -Wpedantic` is the standing
  bar.
- **`make test`** runs 16 test binaries (`test_knowledge_graph`,
  `test_runtime`, `test_kernel`, `test_memory`, `test_model_provider`,
  `test_ltm_truncated`, `test_clock_timer`, `test_neuron_synapse`,
  `test_calibration`, `test_accumulators`, `test_codegen`,
  `test_reactor`, `test_router`, `test_metacognition`, `test_sensors`,
  `test_message_path`) and `test_smoke` (scripted `./agi -i` sessions).
  Between them they link roughly 20 of 318 files. The other ~298 files
  are compile-checked only — changing most modules has **no safety
  net**; verify by scripted interactive runs and say so in the PR.
- **CI** (`.github/workflows/ci.yml`): `build-and-test` (schema syntax
  check → `make` → scripted interactive exercise with grepped strings +
  restart-recall → `make test` → `make clean`), `sanitizers` (same test
  binaries under ASan+UBSan), `windows-msvc` (manifest check + build only).
  A green CI run establishes only that those checks passed for that
  revision; it does not validate every source file or registered module.

---

*Seeded from the 2026-12-05 system analysis and module-by-module review,
verified against the clone's sources. Corrections welcome — if you find a
claim here that the code contradicts, fix this file in the same PR as the
code.*
