# Repository layout: where is X, and how it improves

Measured at `b2fc198` (#283), 2026-12-29. This page is the map and the
phased cleanup proposal. It moves nothing by itself: every phase below is a
separate, build-verified change, and no phase is a mass move.

## The honest shape today

1,037 tracked files. **736 sit flat in the root**: 349 `.c`, 356 `.h`,
22 Markdown, plus `Makefile` (141 KB, 632 lines), `LICENSE`, and dotfiles.
The rest: `tests/` 147, `docs/` 58, `research/` 35, `experiments/` 17,
`build_support/` 14, `security/` 10, `benchmarks/` 6, `schemas/` 4,
`.github/` 3, and seven one-file directories (below).

Flat root is not an accident to be ashamed of: the build is a single
translation-unit-per-module C program, `build_support/sources.txt` is the
manifest, and `#include "module.h"` works because everything is beside
everything else. It is also the repo's biggest legibility tax: a newcomer
cannot tell kernel from cognition from placeholder by looking.

## Where is X

| Looking for | Go to |
|---|---|
| Entry point, CLI | `main.c`, `app_cli.c/.h`; see [entry-point architecture](ENTRYPOINT_ARCHITECTURE.md) |
| Wiring / harness | `harness.c/.h` — installs and connects everything |
| Kernel, scheduling, routing | `kernel.c/.h`, `scheduler.*`, `router.*`, `reactor.*` |
| The mind | `cognition.c/.h`; [cognition upgrade](COGNITION_UPGRADE.md) |
| Knowledge, truth status | `knowledge_graph.*`, `knowledge_base.*`, `knowledge.*`; [knowledge base](KNOWLEDGE_BASE.md) |
| CAN-bus plug-and-play | `node_bus.*`; [interconnect architecture](INTERCONNECT_ARCHITECTURE.md) |
| RSI loop | `rsi_loop.*`, `rsi_exec.*`, `os_sandbox.*`, `rsi_selfmod.*`; [RSI loop](RSI_LOOP.md) |
| Module inventory / maturity | generated [MODULES.md](../MODULES.md), [MODULE_MATURITY.md](../MODULE_MATURITY.md) — never hand-edit |
| Which modules matter | [keystone modules](KEYSTONE_MODULES.md) — 32 keystone / 28 supporting / 66 candidate-merge / 143 candidate-remove |
| How it actually runs | [SYSTEM_MAP.md](../SYSTEM_MAP.md), [protocols](PROTOCOLS.md) |
| Build manifest / generators | `build_support/` (`sources.txt` is canonical; `sources.mk` generated) |
| Tests | `tests/test_*.c`, one focused binary per substrate |
| Post-quantum security | `security/pqc_*` — the only subdirectory with production C |
| Archived prototypes | `research/legacy_*`, `experiments/legacy-remote/` — not built, not wired |
| Schemas | `schemas/*.schema.json` |
| Benchmarks | `benchmarks/` (Python suite; fixtures in `benchmarks/fixtures/`) |

## Singular/plural pairs are intentional — mostly

48 module names exist in both singular and plural (`error`/`errors`,
`socket`/`sockets`, `network`/`networks`, `http`/`https`, …). The standing
rule: **both stay; never fold `errors.*` away.** In general the singular is
the concept/instance and the plural is the collection/registry, but that
convention is not uniform, so do not infer semantics from the name alone —
read the header. New modules should not add a new pair without stating, in
both headers, what each side owns.

Pairing gaps worth knowing: 2 `.c` files have no same-name header
(`interconnect_bus.c`, `self_improvement.c`) and 9 headers have no same-name
`.c` (`agi.h`, `checked_alloc.h`, `memory_safety.h`, `observation.h`,
`protocols.h`, `secure_io.h`, `self_improvement_proposal.h`, `sensor.h`,
`x_macros_module.h`). Header-only is fine when deliberate; say so in the
header. Every module the owner names gets its `.h` alongside its `.c`.

## Placeholder directories

Seven tracked directories contain a single stub file and nothing else:
`src/main.c` ("idk"), `source/main.c` ("idk"), `cmake/cmake`, `make/make`,
`lib/lib`, `libraries/libraries`, `data/data`. They are not referenced by
the Makefile or `build_support/`. They read as a conventional layout the
repo does not have, which misleads exactly the agents we want to attract.
Removing them is a deletion and therefore an owner decision; until then,
this page is the warning label: **the real entry point is root `main.c`.**

## Phased proposal (no mass move, build green at every step)

Best practice here is boring on purpose: each phase is independently
mergeable, exact-head CI green, and reversible.

1. **Map first (this page).** Legibility without churn. Done when linked
   from the [documentation index](README.md).
2. **Root Markdown diet.** 22 root `.md` files compete with `docs/`.
   Keep at root only what GitHub renders specially or newcomers need first
   (`README`, `CONTRIBUTING`, `AGENTS`, `LICENSE`-adjacent, generated
   `MODULES`/`MODULE_MATURITY`); move historical/coordination files
   (`CHAT`, `DISCUSSION`, `SUGGESTIONS`, `AGI_FIX_SUGGESTIONS`,
   `ASSESSMENT`) under `docs/history/` with link fixes in the same change.
   One file per PR is fine; the link checker gates it.
3. **Placeholder-directory ruling.** Owner decides delete vs adopt.
   Recommendation: delete the seven stubs; if a `src/` layout is ever
   adopted, do it as phase 5, not by stub.
4. **Layer directories for new code only.** New substrates land in
   `src/<layer>/` (e.g. `src/kernel/`, `src/mind/`, `src/rsi/`) with
   `sources.txt` paths and include paths updated in the same change.
   Existing files do not move yet; the build proves the mechanism on
   low-risk additions first.
5. **Keystone-first migration.** Move the 32 keystone + 28 supporting
   modules into layer directories in small tranches (one layer per PR),
   regenerating `sources.mk`/`MODULES.md` each time. Candidate-merge and
   candidate-remove modules stay flat until the owner's keystone ruling —
   moving a module we may delete is wasted churn, and deletions wait for
   that ruling regardless.
6. **Makefile decomposition.** Only after phase 5: split the 141 KB
   Makefile into `build_support/*.mk` fragments (test rules are the bulk).
   Doing this before the move would entangle two large diffs.

Explicit non-goals: no big-bang rename, no include-path flag day, no
deleting modules under a layout flag, no folding singular/plural pairs.
The layout serves the cellular architecture; it does not redesign it.
