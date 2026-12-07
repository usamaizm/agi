# System map — how agi actually runs

Read this first. It describes the system as it behaves today, not as the
architecture documents intend it to become. Where the two differ, this file
says so explicitly. Companion docs: [ARCHITECTURE.md](ARCHITECTURE.md)
(intended invariants), [EVALUATION.md](EVALUATION.md) (verified baseline),
[AGENTS.md](AGENTS.md) (workflow + traps), `docs/NERVOUS_SYSTEM.md`
(signaling architecture — first paths implemented 2026-12-06; see
`docs/PROTOCOLS.md` for what actually runs), the cognition upgrade
design (planned thinking rebuild — design only), and
`docs/PROJECT_ASSESSMENT.md` (project-level verdict + roadmap).

> **Currency note.** Drafted 2026-12-05; updated 2026-12-06 for the
> emergent coding run (registry generation, first real message path,
> router in the send path, reactor loop as the default, plumbing +
> save-on-exit, protocols, sensor accumulators).
> File:line citations were verified in the clone; re-verify line numbers
> against current main before relying on them. If a PR changes entry
> points, stores, persistence, or registry mechanics, update this file in
> the same PR.

**Scale:** 318 `.c` + 321 `.h` = 639 source files, all in the repo root
(flat layout). 286 registered module entries (285 unique module files;
`pipe`/`pipes` share `pipes.c`). ~285 `*_module_state()` global
singletons. Test binaries link roughly 20 of 318 files. 24 of 286
modules have a header comment (core/plumbing files covered 2026-12-06;
see `MODULES.md`) — for the rest, infer a file's role from its `*State`
struct and its callers, not from its name (names systematically
overclaim; see "Warnings").

---

## 1. Entry points and modes

One `main()` (end of `main.c`), three modes selected by `argv[1]`.
All modes now share startup and the common save/cleanup shutdown path.

| Mode | Invocation | What runs | Cognition state |
|---|---|---|---|
| Default | `./agi` | `reactor_loop()`: wait for mailbox events or explicit timer deadlines; dispatch ready work through the adaptive scheduler | Registered singleton, activated by runtime events |
| Interactive | `./agi -i` | Blocking `fgets` REPL in `main.c`; direct language and cognition calls; reactor loop is not running | Registered singleton |
| Research REPL | `./agi -a` | Experimental REPL in `agi.c`; now uses the same registered cognition singleton | Registered singleton |

`think.c` also uses the registered cognition singleton; it no longer owns a private `Cognition`. The legacy `AGICore` object in `main.c` remains a separate beliefs/drives/planning state and has not yet been reconciled with `Cognition`.

### Startup sequence

`init_run()` runs five phases; bootstrap/network/ready are currently print-only:

1. **Memory** — `context_init()`.
2. **Modules** — `kernel_init()` → `module_registry_register_all()` → source scanner → semantic web / ECC → `module_registry_init_all()` → inference/planning/meta initialization → real message-handler wiring and router seed rules.
3. **Network** — print-only; no socket transport is active.
4. **Ready** — print-only.

After `init_run()`, `main()` loads the current persistent stores, initializes the separate `AGICore`, installs signal handlers, and dispatches to the selected mode. Startup currently discards several store-load return values; that remains a reliability issue.

### Shutdown

All modes now return through `main()`'s common shutdown path. It calls `save_all_stores()` and then `module_registry_cleanup_all()`. The save routine currently covers knowledge, memory, working memory, episodic memory, counterfactual memory, and long-term memory; cognition and the knowledge-graph triple store are not yet persisted through this path.

## 2. The real execution paths

### Autonomous loop (default mode)

The default mode calls `reactor_loop()`. There is no heartbeat timer, tick counter, or periodic module sweep. The kernel waits for a mailbox notification or an explicit timer deadline. A bounded 250 ms wait fallback exists only so a signal-handler shutdown flag is observed; timeout expiry does not activate application work.

On a wake, `kernel_poll_once()` currently scans registered mailboxes, submits ready mailboxes to the adaptive scheduler, and dispatches selected work. Handler-generated causal messages are discovered in bounded subsequent rounds (up to 64 per pass). **Callbacks still execute serially on the reactor thread.** This is event-driven activation and adaptive dispatch, not yet concurrent asynchronous execution. The mailbox scan is also still O(number of registered modules) per wake; an explicit ready queue is a future improvement.

### Interactive path (`-i`)

Direct calls only — the reactor loop is not running. Each input line goes through the language path, then `cognition_perceive(cog, input)` exactly once, then `cognition_cycle(cog)`. A cycle no longer re-perceives the previous observation. The interactive path uses the same cognition singleton as the `-a` and `think` paths.

### Research REPL (`-a`)

The alternate REPL in `agi.c` uses `cognition_module_state()`; it no longer creates a stack-local cognition instance. It returns through the same main shutdown path, so save and cleanup are not skipped. Its response path is deliberately deterministic and reports stored relations/candidate inferences rather than selecting random claims.

### Message/port system

The port fabric is the in-process transport. `working_memory` and `event_bus` have real message handlers; most other registered modules still share `dummy_handler`. Sensors and explicit producers can send events, and the router is consulted on sends. See `docs/PROTOCOLS.md` for the exact message contracts and current consumers.

### Scheduler/runtime boundary

The kernel owns the scheduler instance that arbitrates ready mailbox work. The separately registered `scheduler` module still has its own state and no-op callback; it is redundant and should be removed or made the single service instance. The current runtime has no worker pool, futures, deadline enforcement for running callbacks, cancellation propagation, or concurrent per-module state ownership.

## 3. Stores and who owns them

**11 distinct stores.** Production caller counts (grep-verified, tests
excluded) tell the real story:

| Store | Owner / access | Production callers | Persisted? |
|---|---|---|---|
| `semantic_web` | free-standing global (`semantic_web.c`) | **59** — the de-facto brain; `language_run` learns + generates from it every chat turn | `semantic_web.dat`, rewritten on nearly every mutation |
| `cognition` concepts/relations | singleton (`cognition_module_state()`) | 4 entry points; hub that writes into wm/episodic/memory/counterfactual/attention/ToM singletons | **Never** — no save function exists |
| `knowledge` (flat facts) | singleton (`knowledge.c`) | `teach:` writes; ~25 modules read `fact_count` directly | `knowledge.dat` (facts only) |
| `memory` (STM/LTM-tagged items) | singleton (`memory.c`) | 2 — cognition records every event; `recall` fallback | `memory.dat`, transactional load |
| `working_memory`, `episodic_memory` | singletons | 4–5, cognition only | `wm.dat`, `episodes.dat` via `persistence.c` |
| `counterfactual` | singleton | cognition + display | `counterfactuals.dat` via `persistence.c` |
| `kg_*` triple store | plain library (`knowledge_graph.c`, `kg_*` API); registered as the `"knowledge_graph"` module since PR #30 (`knowledge_graph_module` folded in) | No production query path in `main` yet; `code_generation` KG ops call `kg_add`/`kg_query` when a program runs (none run in production yet) | Escaped TSV, atomic save — **not wired into main** (draft PR #34) |
| `semantic_memory` | singleton | **0** — registered, stays empty forever | No |
| STM/LTM/`resource` cache | free-standing (`short_term_memory.c`, `long_term_memory.c`, `resource.c`) | ltm loads at `ltm_init` and saves via `save_all_stores` (since 2026-12-06); stm/resource still uncalled | `ltm.dat` (binary) |
| `AGICore` beliefs/drives | `static` in `main.c` | `beliefs`/`drives` commands | No |

One user utterance fans out to **four unconnected stores** (semantic_web,
cognition concepts, episodic+memory, knowledge via `teach:`), and almost
nothing cross-reads: a taught fact is invisible to chat generation; a
cognition relation is invisible to knowledge/semantic_web. "Concept" and
"relation" are each implemented 5–7 times with incompatible structs. The
three Cognition instances share the same satellite singletons, so satellite
state can't be attributed to a brain, and `stats` shows different brains in
`-i` vs `-a`.

## 4. Registry mechanics

- **Inventory = one X-macro list:** 286 `MODULE_ENTRY(TOKEN, run_fn)` lines
  in `x_macros.h`. The same list generates the `ModuleID` enum, the
  `module_port_names[]` table, and the registration calls. Port name
  strings come from 286 `PORT_*` defines in `module_registry.h`.
- **Capacity:** `MAX_PORTS 320` (`port.h`) — 42 free slots — guarded by a
  compile-time typedef check in `module_registry.c`, and the `REG` macro
  now reports registration failures to stderr (PR #2). Historical note:
  before PR #2 the cap was 256 and registration failure was ignored, so
  **24 of 280 modules silently never registered** (incl. `api`, `config`,
  `alignment`). That specific failure is fixed, and the strcmp chains
  are generated now (next bullet), so the silent-failure mode is
  closed at build time.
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

All paths are CWD-relative. Full detail: `docs/PERSISTENCE.md`.
`save_all_stores()` (`main.c`) covers **6 stores** (knowledge, memory,
wm, episodic, counterfactual, ltm), reports per-store results, and runs
at shutdown (save-on-exit, since 2026-12-06) followed by
`module_registry_cleanup_all()`. **Cognition itself is never
persisted.** Startup auto-loads 4 stores + knowledge/ltm in their
inits, discarding results. `-a` mode does not save on exit.

| File | Format | Written when | Checked? |
|---|---|---|---|
| `knowledge.dat` | Text, count + facts (patterns/associations/inferences dropped) | Every 10th add, cleanup (dead), `save` | Yes |
| `memory.dat` | Text header + length-prefixed items | `save` only | Yes — transactional load (candidate-swap) |
| `wm.dat`, `episodes.dat`, `counterfactuals.dat` | Pipe-delimited text (`persistence.c`) | `save` only | **No** — unchecked writes; a `\|` in content corrupts records |
| `semantic_web.dat` | Pipe-delimited text, edges as raw array indices | **On nearly every mutation** (whole-file rewrite) | **No** — void return, silent fopen failure |
| `ltm.dat` | Raw binary, native-endian | `save` + shutdown (via `ltm_save`) | Load is bounds-checked (`test_ltm_truncated`) |
| kg path (caller-supplied) | Escaped TSV, `# AGI-KG 1` header | Tests only | **Yes — atomic mkstemp+fsync+rename, rollback load (the gold standard)** |
| `agi_backup.dat` | Header only | Periodic | Decorative — `backup_restore` is a stub; contains no store data |
| `agi.conf` | key=value | On demand | No |

Traps: `make clean` deletes `state.kb` (never written by current code) but
**not** `semantic_web.dat` (written constantly). Only kg uses atomic
rename; the rest truncate-in-place, so a crash mid-save destroys prior
state. "I saved but it forgot" is structural, not a bug to find.

## 6. Where do I change X?

| Task | Files |
|---|---|
| Add an interactive command | `run_interactive` in `main.c`: add a `strcmp(io->input, …)` arm **and** a line in the `help` text. Display commands read `*_module_state()` directly. |
| Change chat responses | `language.c` (response cascade: taught rule → model provider → semantic web → semantics → fallback), then the fallback chain in `main.c` (hypothesis/goal/relation/concept strings). |
| Change `teach:` / `know` | `main.c` teach handler (stores the complete `x = y` rule via `knowledge_add`) + `knowledge.c`. Taught rules are exact-match lookups, not learning. |
| Change cognition behavior | `cognition.c` (9-stage `cognition_cycle`: perceive → learn → WM → episodic → curiosity → reason/counterfactual → goal → plan → act). Remember there are 3 Cognition instances + `AGICore`; satellite writes go to wm/episodic/memory/counterfactual/attention/ToM singletons. |
| Add a module | Follow the checklist in `AGENTS.md`. The strcmp chains are generated — run `python3 build_support/gen_registry_chains.py` and `gen_modules_md.py`; the build gate fails on drift. |
| Add/remove/rename a `.c` file | `build_support/sources.txt` **and** `build_support/sources.mk` must agree with each other and with the root `*.c` set, or `make` fails at the manifest gate (`build_support/check_source_manifest.py`). |
| Change a save format | The owning store file (`knowledge.c`, `memory.c`, `persistence.c`, `semantic_web.c`, `knowledge_graph.c`) + update the table in §5 of this file. Prefer the kg pattern (escaped, validated, atomic). |
| Wire a store into the live path | Check the caller-count table in §3 first — if it says 0, you are wiring dead code; say so in the PR. `kg_*` persistence wiring is draft PR #34. |
| Change port/transport behavior | `port.c`/`port.h` (queues, waits, send hook) and `kernel.c` (dispatch, router hook). Production traffic exists (sensors→working_memory, timers); verify with `tests/test_runtime.c`, `tests/test_kernel.c`, `tests/test_message_path.c`. |
| Add a test | New file in `tests/`, a build rule + `TEST_BINS` entry in `Makefile`, run line in the `test` target. Assert-based, in the style of `tests/test_knowledge_graph.c`. |
| Change build flags / CI | `Makefile` (one-shot compile of all sources; no incremental build) and `.github/workflows/ci.yml` (3 jobs: build-and-test incl. scripted interactive exercise, sanitizers, windows-msvc build-only). |
| Understand a module's real status | The 2026-12-05 module review verdicts (25 sound / 95 needs-work / 29 rewrite / 162 dead-or-dummy) — summarized in `EVALUATION.md`; per-module detail in the review's group files. Do not trust the module's name. |

## 7. Warnings — read before trusting anything

- **The message architecture is partially live.** The kernel/ports/router/reactor carry real traffic for `working_memory` and `event_bus`; most of the 286 registry entries still share `dummy_handler`. Reward buffer still has 0 readers; `schemas/*.json` are consumed by no runtime code (CI syntax-checks them only); `module_manifest.c` is an unvalidated string table. Most coupling is still direct calls on global singletons. `docs/PROTOCOLS.md` is the honest boundary of what flows.
- **One cognition singleton plus one separate legacy core.** `-i`, `-a`, and `think` now share the registered `Cognition` state; `AGICore` remains separate for legacy beliefs/drives/planning commands. Cognition persistence is not wired.
- **Registered ≠ supported.** The registry still exposes a large experimental catalogue. Only a small number of modules have real message handlers; registration, compilation, and a callback name are not evidence of working capability.
- **Initialization still has duplication.** `inference_init`, `planning_init`, and `meta_init` are invoked after the registry initialization chain; review whether these calls are necessary. Startup also ignores some persistence-load return values.
- **Name collisions remain.** The inventory records many singular/plural pairs and C-keyword-like filenames. Check the actual implementation and callers rather than inferring behavior from names.
- **Tests cover a narrow subset.** `cognitive_tests.c` and `test_main.c` are not equivalent to the configured component suite. See §8 and `docs/REPOSITORY_REVIEW.md`.
- **Diagnostics and reward claims must be evidence-based.** This branch removes fabricated telemetry/audit rewards, synthetic vitals values, and random graph mutation. Other experimental perception modules still require source/device evidence. Safety/ethics functions still have no production callers; displayed settings are not enforcement.
- **Confirmed dead or misleading code is eligible for removal.** Preserve useful research material when it has a clear experimental boundary; do not keep dead code or misleading behavior in the supported runtime merely for compatibility.

## 8. Build and test — commands and what they actually cover

```sh
make        # manifest + freshness checks, then ONE-SHOT compile of all 318 .c files
make test   # 17 assert-based binaries + smoke (see below)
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
- **`make test`** runs 17 test binaries (`test_knowledge_graph`,
  `test_runtime`, `test_kernel`, `test_memory`, `test_model_provider`,
  `test_ltm_truncated`, `test_clock_timer`, `test_neuron_synapse`,
  `test_calibration`, `test_accumulators`, `test_codegen`,
  `test_reactor`, `test_router`, `test_metacognition`, `test_sensors`,
  `test_message_path`, `test_checked_alloc`) and `test_smoke`
  (scripted `./agi -i` sessions).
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
