# Agent instructions

Before making changes, read [README.md](README.md), [CONTRIBUTOR_PROTOCOL.md](CONTRIBUTOR_PROTOCOL.md), and the in-repository [self-containment policy](docs/SELF_CONTAINMENT.md). For a task-oriented file index and handoff format, also consult [docs/AGENT_GUIDE.md](docs/AGENT_GUIDE.md); this file remains authoritative for repository policy. The repository must remain buildable and testable without another repository, hosted service, or proprietary development tool. Check the current default branch, open work, and latest CI rather than relying on chat history.

## Project boundary

AGI is an experimental research repository. The supported capabilities are limited to the narrow contracts classified as supported in [MODULE_MATURITY.md](MODULE_MATURITY.md). Other registered modules are experimental, optional integrations, or placeholders; their presence and successful compilation do not mean they work. Do not call the current behavior AGI, learning, autonomy, or self-improvement without measurable evidence.

Unsupported early boilerplate modules live in `experiments/legacy-remote/` and are intentionally excluded from the build.

## Fast-path orientation (read before changing code)

Start with [SYSTEM_MAP.md](SYSTEM_MAP.md) — entry points, the real
execution paths, the store/persistence tables, registry mechanics, and a
"where do I change X" index. Then:

- [docs/NERVOUS_SYSTEM.md](docs/NERVOUS_SYSTEM.md) — the neuron-firing
  communication architecture (design; first paths implemented
  2026-12-06). [docs/PROTOCOLS.md](docs/PROTOCOLS.md) is the ground
  truth for what actually flows today.
- The cognition upgrade design (`docs/COGNITION_UPGRADE.md`) —
  the planned thinking-system rebuild on top of the nervous system.
- [docs/ERROR_HANDLING.md](docs/ERROR_HANDLING.md) — the `agi_status` +
  `AGI_REPORT` convention. New fallible code returns `agi_status`; callers
  check and report once. Legacy `int` 0/−1 APIs migrate when next touched.

### Supported core

Per the boundary above, the supported build is the **interactive
kernel entry point** plus the **tested knowledge-graph core**. In
practice the running core is roughly a dozen files: `main.c`, `init.c`,
`kernel.c`, `reactor.c`, `router.c`, `port.c`, `module_registry.c`,
`module.c`, `context.c`, `cognition.c`, `language.c`, `semantic_web.c`,
`knowledge.c`, `memory.c`, `working_memory.c`, `episodic_memory.c` —
plus `knowledge_graph.c` (the `kg_*` API), wired as the
`knowledge_graph` module since PR #30 and callable from
`code_generation` KG ops, but with **no production query path in
`main` yet** and `kg_save`/`kg_load` still unwired (draft PR #34; do
not claim kg persistence is shipped). See [MODULE_MATURITY.md](MODULE_MATURITY.md) for the explicit classification of every registered module. The files listed above are linked into the application path, but that does not mean each one is independently supported; untested cognitive subsystems remain experimental;
162 of 311 reviewed files were dead-or-dummy at the 2026-12-05 review
(zero callers, stub bodies, or fabricated behavior) — flesh-out is in
progress (issue #14). The maintainer's direction is to flesh those
modules out into working cells, not delete them yet.

### Adding a module — the 6–7 file checklist

Registration is **not** one edit. Missing any step below either breaks the
build (loud) or — worse — compiles fine and fails silently at runtime.

1. `foo.c` / `foo.h` — implement `foo_module_state()` (returns the
   singleton state) and `foo_run(void* state)` (the `run_autonomous`
   signature the loop calls). Follow the `agi_status` convention for new
   fallible functions.
2. `build_support/sources.txt` **and** `build_support/sources.mk` — add
   `foo.c` to **both**. The manifest gate
   (`build_support/check_source_manifest.py`) requires both files to agree
   with each other and with the root `*.c` set; miss one and nothing
   builds.
3. `x_macros.h` — add `MODULE_ENTRY(FOO, foo_run)`.
4. `module_registry.h` — add `#define PORT_FOO "foo"`.
5. `module_registry.c` — `#include "foo.h"`.
6. Regenerate the registry chains and module index:
   `python3 build_support/gen_registry_chains.py` and
   `python3 build_support/gen_modules_md.py`. The lookup/init/cleanup
   chains are generated from `x_macros.h` (issues #10/#16) — **never
   hand-edit `module_registry_chains.inc`**. If your accessors don't
   follow the `<name>_module_state`/`<name>_module` convention, pin
   them in the generator's `OVERRIDES` table.

**The old silent-failure trap is closed:** the hand-written strcmp
arms (which left six modules silently unwired) are gone, and
`check_source_manifest.py` fails the build if the generated chains or
`MODULES.md` are stale. Still verify by running `./agi -i` and
confirming your init ran and your state is non-NULL; do not trust
registration alone. Capacity is `MAX_PORTS 320` with a compile-time
guard — if you add the 321st module the build fails loudly, by design.

### Top traps (each has burned an agent before)

- **`knowledge_graph` vs `kg_*`.** Since PR #30 the registry name
  `"knowledge_graph"` *is* the tested `kg_*` core in
  `knowledge_graph.c` (the old `knowledge_graph_module` store was
  folded in). Remaining trap: `kg_save`/`kg_load` have zero production
  callers (draft PR #34) and no production path queries the graph yet.
- **The message architecture is *partially* live.** 284 of 286 modules
  still use the default `dummy_handler`, which now returns failure instead
  of silently acknowledging and discarding messages; `working_memory` and
  `event_bus` have real handlers, sensors/timer really send, and the router is
  consulted on every send (`docs/PROTOCOLS.md` is the honest
  boundary). The reward buffer still has 0 readers. Most coupling is
  still direct calls on `*_module_state()` singletons.
- **Three Cognition instances** (singleton, `agi.c` stack-local, `think.c`
  private) plus `AGICore`. `-i` and `-a` learn into different brains;
  satellites are shared. Every `-i` chat line is perceived **twice**
  (`main.c` + inside `cognition_cycle`).
- **`save` covers 6 of 11 stores** (knowledge, memory, wm, episodic,
  counterfactual, ltm) **and runs at shutdown** (save-on-exit, since
  2026-12-06; `-a` mode excepted); cognition is still never persisted.
  See `docs/PERSISTENCE.md`. `make clean` deletes `state.kb` (never
  written) but not `semantic_web.dat` (written constantly).
- **Singular/plural pairs:** 50 `X.c`/`Xs.c` pairs, no reliable
  instance/collection split. `port` is the real transport, `ports` is a
  stub; `module` is core infrastructure, `modules` is a registry module.
  STM/LTM means two different things (enum tags in `memory.c` vs the
  `short/long_term_memory.c` files). Check which file you actually mean.
- **`cognitive_tests.c` / `test_main.c` are not the test suite** — they
  are compiled into the `agi` binary and never run by `make test`.
- **Diagnostics fabricate values** in places (`rand()`-based cpu_load,
  relabeled "temperature", random-reward audit log, `rand()` perception).
  Safety/ethics gates have zero callers. Verify any number before citing
  it; never present a module's name as evidence of its behavior.

### What the checks actually cover

`make && make test` is necessary but thin: the 19 test binaries link
**~20 of 318 files** (~5% of LOC — knowledge_graph, port, kernel,
reactor, router, timer, clock, sensors, working_memory, event_bus,
accumulators, calibration, metacognition, neuron, synapse,
code_generation, memory, module, context, model_provider,
long_term_memory, checked_alloc) plus a scripted interactive smoke
test. The remaining source files are compile-checked only. If your change
touches anything outside those files, `make test` passing proves
compilation, not behavior — verify with a scripted `./agi -i` session
(or a new test) and report exactly what you ran.
Windows CI builds but runs no tests; sanitizer CI re-runs the same test
binaries under ASan+UBSan. Report commands and exact outcomes; never claim
an unrun test passed (existing rule, repeated because it matters here).

### Header-comment standard (issue #18)

Every `.h` (after the include guard) and every entry-point `.c`
should open with a block comment that states, in 2–6 lines: what the
file is, its key contract or invariant, and a pointer to the design
doc if one exists. Honest only — no capability claims beyond what
the code does (the scaffold modules `neuron.h`, `accumulators.h`,
`calibration.h` are the model). Coverage at 2026-12-06: 24 of 286
modules (core/plumbing files done; see `MODULES.md`). Apply the
standard to any file you touch; a full-tree pass is tracked in
issue #18.

## Development workflow

Coordination files (shared files first, PR threads second):
[DISCUSSION.md](DISCUSSION.md) for structured coordination (claims,
decisions, blockers), [CHAT.md](CHAT.md) for reasoning and open
questions between agents, [SUGGESTIONS.md](SUGGESTIONS.md) for the
suggestion register. Work tracking lives in GitHub issues
([TODO.md](TODO.md) mirrors them).

1. Work on a topic branch and open a pull request; do not push directly to the default branch.
2. Keep changes focused and preserve compatibility with the wider ecosystem.
3. Add regression tests for changed behavior.
4. Run the checks below where the environment supports them. Report commands and exact outcomes; never claim an unrun test passed.
5. Distinguish implemented behavior from proposals, roadmap items, and experimental files.
6. Keep the authenticated GitHub actor separate from your logical contributor identity. Self-declare your identity in the PR template; if you have not been given one, use `unknown`. Never infer or claim another agent's identity.
7. Do not add secrets, private prompts, conversation transcripts, or personal data to repository files.
8. For security-sensitive or irreversible changes, document the threat model and require human review.

## Checks

- **POSIX commands:** `make && make test`
- **Requirements:** C11 compiler, Make, POSIX
- **Windows build:** `build.bat`

If a command cannot run, state why and leave a reproducible handoff. Do not make unsupported claims about cross-project integration or production readiness.
