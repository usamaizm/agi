# Build, run, and test

This page documents the commands and CI checks defined by the repository's current Makefile, build.bat, and .github/workflows/ci.yml. If those files change, update this page in the same pull request.

## Requirements

- POSIX build: C11 compiler (GCC or Clang), GNU Make, Python 3, and pthreads.
- Windows build: Visual Studio C++ Build Tools / MSVC and Python 3.
- The POSIX link step uses -lm -pthread by default.

## POSIX build

From the repository root:

~~~sh
make -j4
~~~

The default target runs `build_support/check_source_manifest.py`, which validates the canonical source list and generated artifacts (registry chains, module index, module maturity inventory, and derived Makefile source list), plus `build_support/check_self_containment.py`, which guards known unsupported integrations against regressing to fabricated success or simulated activity, and `build_support/check_no_strcpy.py`, a ratchet gate that keeps plain `strcpy` out of migrated production files (per-file ceilings for the sites still baselined from earlier migration tranches; use `safe_strcpy(dest, src, sizeof(dest))`), plus `build_support/check_no_unbounded_string.py`, which bans unbounded `strcat`/`sprintf`/`vsprintf`/`gets` calls and the remaining-space misuse of `safe_strcat` (its size argument is the total destination size). The default POSIX compiler flags include `-Werror`: warnings in application or test code fail the build. The build compiles each C translation unit into `build/obj/` and links those objects into `agi`. Compiler-generated `.d` files track included headers, so changing one source or one of its included headers rebuilds only affected objects. The first build compiles all listed sources; later builds reuse unchanged objects.

Useful commands:

~~~sh
make test
make check-self-containment
make check-no-strcpy
make check-no-unbounded-string
make check-format-hygiene
make check-docs-freshness
make check-test-bins
python3 build_support/check_markdown_links.py
./agi
./agi teach sky = blue
./agi run --mode reactor
./agi run --mode autonomous
./agi --help
make clean   # WARNING: also deletes persisted state files (see below)
~~~

- ./agi prints read-only status by default (no interactive REPL).
- ./agi teach sky = blue runs one command and exits.
- ./agi run --mode reactor starts the event-driven driver.
- ./agi run --mode autonomous starts the event-driven driver with autonomous demonstration setup.
- The retired terminal REPL and experimental -i / -a switches are rejected; select a runtime explicitly with 'agi run --mode reactor' or 'agi run --mode autonomous'.
- --help lists the supported launch modes. Desktop and browser adapters are not implemented yet; see [Entry-point architecture](ENTRYPOINT_ARCHITECTURE.md).
- make clean removes the POSIX and Windows executables, declared test binaries, and the object/dependency directory; it preserves persistent application state. make clean-state deletes persisted state files explicitly.

## Test suite

`make check-docs-freshness` (also a `make test` prerequisite) gates the
canonical documentation surface: [milestone status](MILESTONE_STATUS.md)
must be dated and name its observed `main` baseline, handler/module count
claims in the canonical docs must agree with each other and with the
`x_macros.h` registry, generated `MODULES.md`/`MODULE_MATURITY.md` must
match their generators (never hand-edit them), and repository-local
Markdown links must resolve. It catches count/date/link/generated drift;
it does not prove prose claims true.

`make test` builds and runs the C test binaries in the Makefile's
`TEST_BINS` variable, followed by `TEST_SMOKE_BIN`. **The Makefile is the
canonical test-target inventory; this guide intentionally does not copy the
full list.** Test sources live under `tests/`. Add a test binary to
`TEST_BINS` and its build rule in the same change; add its purpose and
coverage boundary to the test source or the relevant subsystem guide.

The suite covers the knowledge graph, runtime ports, kernel, memory, model
provider, persistence parsing, resource property/link contracts, timers, neuron/synapse primitives, calibration,
accumulators, code generation, reactor, router, metacognition, sensors,
message delivery, checked allocation, drive-state lifecycle, scheduler, unavailable integrations,
diagnostics, research modules, runtime services, evidence decisions,
resilience primitives, attention, reasoning, safety, state management,
cognition persistence, bus/fabric, harness integration, integer overflow boundaries, controlled supervised learning, bounded planning lifecycle, explicit goal lifecycle, handler clusters, node bus, platonic representation, RSI loop/executor/self-modification, knowledge base, spatial mapping, assembly, OS sandbox, persistence durability, dynamic loading, and the one-shot
smoke path. (135 unique TEST_BINS entries plus smoke at `749ea94`, 136 with this set's bench harness; the Makefile remains canonical.) A passing binary proves only its own assertions; most application
modules are not directly linked into a dedicated behavioral test.

The application build uses a canonical source list (`build_support/sources.txt`); `build_support/sources.mk` is generated from it. The obsolete unreferenced `test_main.c` registry harness is not part of the application build; maintained tests live under `tests/` and are invoked by `make test`.

A passing test establishes only the assertions in that test. Most source files are not directly linked into a dedicated test binary, so a successful full build must not be described as behavioral test coverage for every module. When changing a component without a focused test, add one or provide a reproducible manual/scripted verification and state its limits.

## Windows

From a Visual Studio Developer Command Prompt:

~~~bat
build.bat
~~~

The Windows build runs the source/generated-file validator, then uses MSVC object files in `build/obj/`. Source-only changes recompile the affected translation units; any root `.h` or `.inc` change conservatively rebuilds all application objects; unchanged builds skip compilation and linking. Removed sources are pruned from the object set. The planner is regression-tested on POSIX CI, while the Windows job exercises the actual compiler and linker. Windows CI does not run the POSIX `make test` suite.

## Continuous integration

The workflow in `.github/workflows/ci.yml` currently defines eight jobs. Its Ubuntu build job also validates all repository-local Markdown link targets and runs POSIX builds with warnings treated as errors (`-Werror`):

1. **build-and-test (Ubuntu):** validates JSON schemas and representative records, tests the MSVC incremental-build planner, builds the application, exercises one-shot behavior and persistence, runs `make test`, and cleans generated files.
2. **sanitizers (Ubuntu):** runs the component suite with AddressSanitizer and UndefinedBehaviorSanitizer.
3. **windows-msvc (Windows):** runs `build.bat`, including source/generated-file validation and the actual incremental MSVC compile/link path, and compiles and runs the Ethernet UDP loopback test and the OS-backed shared-memory contract test. It does not run the full POSIX suite.
4. **offline-core (Ubuntu):** performs a clean build and full default test suite inside a network-disabled Linux network namespace.
5. **focused-message-path (Ubuntu):** builds, runs, and sanitizes the working-memory/episodic message-path integration test.
6. **evaluation-runner (Ubuntu):** tests the deterministic evaluation runner and its schemas.
7. **focused-bus-fabric (Ubuntu):** builds, runs, and sanitizes the bus/fabric integration test.
8. **pqc-openssl-35 (Debian Trixie):** installs and verifies OpenSSL 3.5, then builds and runs the optional PQC QUIC TLS test target.

These jobs establish only their listed checks; they do not prove that every experimental module is behaviorally complete.

A green workflow means these jobs passed for that revision. It does not prove that all registered modules work, that optional model integrations are configured, or that research-level capabilities have been achieved.

### Workflow maintenance notes

- **2026-12-09 (PR #108):** `.github/dependabot.yml` added (weekly GitHub Actions updates, at most 5 open PRs); `actions/checkout` bumped v4→v7 and `actions/setup-python` v5→v7 with Python pinned to 3.12 in the build-and-test and evaluation-runner jobs; a top-level `permissions: contents: read` was added to the workflow.
- **2026-12-09 (PR #110):** the build-and-test job's legacy `./agi -i` / `./agi -a` invocations were replaced with `./agi teach sky = blue` / `./agi run --mode autonomous` when those switches were retired.
- These are factual records of changes that landed; separate maintainer ratification of workflow changes is pending.

## Source and generated-file maintenance

When adding, removing, or renaming a root-level `.c` file, update the canonical `build_support/sources.txt` list and regenerate the derived Makefile include with `python3 build_support/gen_sources_mk.py`. Do not edit `build_support/sources.mk` by hand. Follow [AGENTS.md](../AGENTS.md) for module registration and generated registry/index steps. Do not hand-edit generated registry chains, module names, or the module maturity inventory. Regenerate the maturity inventory with `python3 build_support/gen_module_maturity.py` when changing `x_macros.h` or the maturity manifest. Run the same validator used by the build:

~~~sh
python3 build_support/check_source_manifest.py
~~~

## Reporting verification

In a pull request, list the exact commands run and their outcomes. Separate build success, focused test success, full test success, sanitizer success, and manual checks. If an environment prevented a check, mark it **not run** and explain why; never infer a pass from another check.
