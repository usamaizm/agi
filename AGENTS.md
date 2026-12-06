# Agent instructions

Before making changes, read [README.md](README.md), [CONTRIBUTOR_PROTOCOL.md](CONTRIBUTOR_PROTOCOL.md), and the shared [ecosystem integration contract](https://github.com/usamaizm/AIDB/blob/main/docs/ECOSYSTEM_INTEGRATION.md). Check the current default branch, open work, and latest CI rather than relying on chat history.

## Project boundary

AGI is an experimental research repository. The supported build includes the interactive microkernel entry point and the tested knowledge-graph persistence/reasoning core. Most other modules (cognition, memory, attention, language, emotion, networking, and similar files) are experiments; their presence does not mean they work. Do not call the current behavior AGI, learning, autonomy, or self-improvement without measurable evidence.

Unsupported early boilerplate modules live in `experiments/legacy-remote/` and are intentionally excluded from the build.

## Fast-path orientation (read before changing code)

Start with [SYSTEM_MAP.md](SYSTEM_MAP.md) — entry points, the real
execution paths, the store/persistence tables, registry mechanics, and a
"where do I change X" index. Then:

- [docs/NERVOUS_SYSTEM.md](docs/NERVOUS_SYSTEM.md) — the planned
  neuron-firing communication architecture (design only; the port layer
  exists and is tested but carries no production traffic today).
- The cognition upgrade design (`docs/COGNITION_UPGRADE.md`) —
  the planned thinking-system rebuild on top of the nervous system.
- [docs/ERROR_HANDLING.md](docs/ERROR_HANDLING.md) — the `agi_status` +
  `AGI_REPORT` convention. New fallible code returns `agi_status`; callers
  check and report once. Legacy `int` 0/−1 APIs migrate when next touched.

### Supported core

Per the boundary above, the supported build is the **interactive
microkernel entry point** plus the **tested knowledge-graph core**. In
practice the running core is roughly a dozen files: `main.c`, `init.c`,
`microkernel.c`, `port.c`, `module_registry.c`, `module.c`, `context.c`,
`cognition.c`, `language.c`, `semantic_web.c`, `knowledge.c`, `memory.c`,
`working_memory.c`, `episodic_memory.c` — plus `knowledge_graph.c` (the
`kg_*` API), which is tested but currently has **zero production callers**
(wiring it in is tracked work; do not claim the binary uses it until it
does). Everything else is experimental; 162 of 311 reviewed files are
dead-or-dummy (zero callers, stub bodies, or fabricated behavior). The
maintainer's direction is to flesh those modules out into working cells,
not delete them yet.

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
6. `module_registry.c` — add a strcmp arm for `"foo"` in
   `module_registry_lookup_state` returning `foo_module_state()`.
7. `module_registry.c` — add a strcmp arm for `"foo"` in
   `module_registry_init_by_name` calling your init.

**Steps 6–7 are the silent-failure trap.** Skip them and the module
registers, prints fine, and then runs with NULL state and no init — six
modules are in exactly that state today (`autonomous`, `complaints`,
`counterfactual`, `health`, `theory_of_mind`, `working_memory`). After
adding a module, verify by running `./agi -i` and confirming your init ran
and your state is non-NULL; do not trust registration alone. Capacity is
`MAX_PORTS 320` with a compile-time guard — if you add the 321st module
the build fails loudly, by design.

### Top traps (each has burned an agent before)

- **`knowledge_graph` ≠ `kg_*`.** The registry name `"knowledge_graph"`
  is an unpersisted, uncalled store. The tested core is the `kg_*` API in
  `knowledge_graph.c` — with zero production callers today.
- **The documented message architecture is inert.** All 278 modules share
  `dummy_handler`; there are 0 production senders; the reward buffer has 0
  readers. Real coupling is direct calls on `*_module_state()` singletons.
  Do not look for message flows that don't exist.
- **Cognition ownership is canonicalized:** the runtime, `-i`, `-a`,
  and `think` use `cognition_module_state()`. Do not add local or static
  shadow `Cognition` objects or reinitialize the singleton from an entry
  point. `AGICore` remains a separate legacy beliefs/drives structure.
  Every `-i` chat line is still perceived **twice** until the cognition
  lifecycle fix is merged.
- **Application persistence is coordinated by `state_manager.c`:** startup,
  explicit `save`/`load`, and shutdown must use `state_manager_load()` /
  `state_manager_save()`. The coordinator covers seven stores (including long-term resource memory) but is not a
  cross-store transaction; cognition state is not yet serialized.
- **Singular/plural pairs:** 52 `X.c`/`Xs.c` pairs, no reliable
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

`make && make test` is necessary but thin: the test binaries link **9 of
312 files** (~5% of LOC — knowledge_graph, port, microkernel, memory,
module, context, model_provider, long_term_memory, resource) plus a
scripted interactive smoke test. The other 303 files are compile-checked
only. If your change touches anything outside those 9 files, `make test`
passing proves compilation, not behavior — verify with a scripted
`./agi -i` session (or a new test) and report exactly what you ran.
Windows CI builds but runs no tests; sanitizer CI re-runs the same test
binaries under ASan+UBSan. Report commands and exact outcomes; never claim
an unrun test passed (existing rule, repeated because it matters here).

## Development workflow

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
