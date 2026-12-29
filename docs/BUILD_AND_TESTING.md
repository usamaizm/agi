# Build, run, and test

This page documents the commands and CI checks defined by the repository's current Makefile, build.bat, and .github/workflows/ci.yml. If those files change, update this page in the same pull request.

## Requirements

- POSIX build: C11 compiler (GCC or Clang), GNU Make, Python 3, and pthreads.
- Windows build: Visual Studio C++ Build Tools / MSVC and Python 3.
- The POSIX link step uses -lm -pthread by default.

## POSIX build

From the repository root:

~~~sh
make
~~~

The default target runs `build_support/check_source_manifest.py`, which validates the canonical source list and generated artifacts (registry chains, module index, module maturity inventory, and derived Makefile source list), plus `build_support/check_self_containment.py`, which guards known unsupported integrations against regressing to fabricated success or simulated activity. The default POSIX compiler flags include `-Werror`: warnings in application or test code fail the build. The build compiles each C translation unit into `build/obj/` and links those objects into `agi`. Compiler-generated `.d` files track included headers, so changing one source or one of its included headers rebuilds only affected objects. The first build compiles all listed sources; later builds reuse unchanged objects.

Useful commands:

~~~sh
make test
make check-self-containment
python3 build_support/check_markdown_links.py
./agi
./agi teach sky = blue
./agi --mode reactor
./agi --mode autonomous
./agi --help
make clean
~~~

- ./agi prints read-only status by default (no interactive REPL).
- ./agi teach sky = blue explicitly selects the terminal interface.
- ./agi run --mode reactor runs the event-driven driver.
- ./agi --mode autonomous starts the autonomous demonstration interaction.
- The retired experimental -i and -a switches are rejected; use named --mode values instead.
- --help lists the supported launch modes. Desktop and browser adapters are not implemented yet; see [Entry-point architecture](ENTRYPOINT_ARCHITECTURE.md).
- make clean removes the POSIX and Windows executables, declared test binaries, the object/dependency directory, and the state files listed in the Makefile. It is not a general-purpose backup or data migration command.

## Test suite

`make test` builds and runs the C test binaries in the Makefile's
`TEST_BINS` variable, followed by `TEST_SMOKE_BIN`. **The Makefile is the
canonical test-target inventory; this guide intentionally does not copy the
full list.** Test sources live under `tests/`. Add a test binary to
`TEST_BINS` and its build rule in the same change; add its purpose and
coverage boundary to the test source or the relevant subsystem guide.

The suite covers the knowledge graph, runtime ports, kernel, memory, model
provider, persistence parsing, timers, neuron/synapse primitives, calibration,
accumulators, code generation, reactor, router, metacognition, sensors,
message delivery, checked allocation, drive-state lifecycle, scheduler, unavailable integrations,
diagnostics, research modules, runtime services, evidence decisions,
resilience primitives, attention, reasoning, safety, state management,
cognition persistence, bus/fabric, harness integration, integer overflow boundaries, controlled supervised learning, bounded planning lifecycle, explicit goal lifecycle, and the interactive
smoke path. A passing binary proves only its own assertions; most application
modules are not directly linked into a dedicated behavioral test.

The application build uses a canonical source list (`build_support/sources.txt`) containing normalized repository-relative `.c` paths from the application root and `src/`; `build_support/sources.mk` is generated from it. Research, experiment, test, and archive directories are excluded from application discovery. The obsolete unreferenced `test_main.c` registry harness is not part of the application build; maintained tests live under `tests/` and are invoked by `make test`.

A passing test establishes only the assertions in that test. Most source files are not directly linked into a dedicated test binary, so a successful full build must not be described as behavioral test coverage for every module. When changing a component without a focused test, add one or provide a reproducible manual/scripted verification and state its limits.

## Windows

From a Visual Studio Developer Command Prompt:

~~~bat
build.bat
~~~

The Windows build runs the source/generated-file validator, then uses MSVC object files in `build/obj/` while preserving each source's relative directory. This prevents same-basename translation units in different directories from colliding. Source-only changes recompile the affected translation units; any application `.h` or `.inc` change under the root or `src/` conservatively rebuilds all application objects; unchanged builds skip compilation and linking. Removed sources are pruned from the object set. The planner is regression-tested on POSIX CI, while the Windows job exercises the actual compiler and linker. Windows CI does not run the POSIX `make test` suite.

## Continuous integration

The workflow in `.github/workflows/ci.yml` currently defines seven jobs. Its Ubuntu build job also validates all repository-local Markdown link targets and runs POSIX builds with warnings treated as errors (`-Werror`):

1. **build-and-test (Ubuntu):** validates JSON schemas and representative records, tests the MSVC incremental-build planner, builds the application, exercises one-shot behavior and persistence, runs `make test`, and cleans generated files.
2. **sanitizers (Ubuntu):** runs the component suite with AddressSanitizer and UndefinedBehaviorSanitizer.
3. **windows-msvc (Windows):** runs `build.bat`, including source/generated-file validation and the actual incremental MSVC compile/link path, and compiles and runs the OS-backed shared-memory contract test (`tests/test_shared_memory_os.c`).
4. **offline-core (Ubuntu):** performs a clean build and full default test suite inside a network-disabled Linux network namespace.
5. **focused-message-path (Ubuntu):** builds, runs, and sanitizes the working-memory/episodic message-path integration test.
6. **evaluation-runner (Ubuntu):** tests the deterministic evaluation runner and its schemas.
7. **focused-bus-fabric (Ubuntu):** builds, runs, and sanitizes the bus/fabric integration test.

These jobs establish only their listed checks; they do not prove that every experimental module is behaviorally complete.

A green workflow means these jobs passed for that revision. It does not prove that all registered modules work, that optional model integrations are configured, or that research-level capabilities have been achieved.

### Workflow maintenance notes

- **2026-12-09 (PR #108):** `.github/dependabot.yml` added (weekly GitHub Actions updates, at most 5 open PRs); `actions/checkout` bumped v4→v7 and `actions/setup-python` v5→v7 with Python pinned to 3.12 in the build-and-test and evaluation-runner jobs; a top-level `permissions: contents: read` was added to the workflow.
- **2026-12-09 (PR #110):** the build-and-test job's legacy `./agi -i` / `./agi -a` invocations were replaced with `./agi teach sky = blue` / `./agi --mode autonomous` when those switches were retired.
- These are factual records of changes that landed; separate maintainer ratification of workflow changes is pending.

## Source and generated-file maintenance

When adding, removing, or renaming an application `.c` file under the repository root or `src/`, update `build_support/sources.txt` using a normalized repository-relative POSIX path and regenerate the derived Makefile include with `python3 build_support/gen_sources_mk.py`. Paths must be portable across case-insensitive Windows filesystems; do not use `..`, absolute paths, backslashes, spaces, or Make metacharacters. Do not edit `build_support/sources.mk` by hand. Follow [AGENTS.md](../AGENTS.md) for module registration and generated registry/index steps. Do not hand-edit generated registry chains, module names, or the module maturity inventory. Regenerate the maturity inventory with `python3 build_support/gen_module_maturity.py` when changing `x_macros.h` or the maturity manifest. Run the same validator used by the build:

~~~sh
python3 build_support/check_source_manifest.py
~~~

## Reporting verification

In a pull request, list the exact commands run and their outcomes. Separate build success, focused test success, full test success, sanitizer success, and manual checks. If an environment prevented a check, mark it **not run** and explain why; never infer a pass from another check.
