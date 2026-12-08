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
./agi -i
./agi
./agi -a
make clean
~~~

- ./agi -i starts the interactive REPL.
- ./agi starts the event-driven reactor mode.
- ./agi -a starts the separate AGI-mode interaction path. Do not assume it shares all state or persistence behavior with the interactive mode; consult [Persistence](PERSISTENCE.md) and [System map](../SYSTEM_MAP.md).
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
cognition persistence, bus/fabric, harness integration, and the interactive
smoke path. A passing binary proves only its own assertions; most application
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

The workflow in `.github/workflows/ci.yml` currently defines seven jobs. Its Ubuntu build job also validates all repository-local Markdown link targets and runs POSIX builds with warnings treated as errors (`-Werror`):

1. **build-and-test (Ubuntu):** validates JSON schemas and representative records, tests the MSVC incremental-build planner, builds the application, exercises interactive behavior and persistence, runs `make test`, and cleans generated files.
2. **sanitizers (Ubuntu):** runs the component suite with AddressSanitizer and UndefinedBehaviorSanitizer.
3. **windows-msvc (Windows):** runs `build.bat`, including source/generated-file validation and the actual incremental MSVC compile/link path.
4. **offline-core (Ubuntu):** performs a clean build and full default test suite inside a network-disabled Linux network namespace.
5. **focused-message-path (Ubuntu):** builds, runs, and sanitizes the working-memory/episodic message-path integration test.
6. **evaluation-runner (Ubuntu):** tests the deterministic evaluation runner and its schemas.
7. **focused-bus-fabric (Ubuntu):** builds, runs, and sanitizes the bus/fabric integration test.

These jobs establish only their listed checks; they do not prove that every experimental module is behaviorally complete.

A green workflow means these jobs passed for that revision. It does not prove that all registered modules work, that optional model integrations are configured, or that research-level capabilities have been achieved.

## Source and generated-file maintenance

When adding, removing, or renaming a root-level `.c` file, update the canonical `build_support/sources.txt` list and regenerate the derived Makefile include with `python3 build_support/gen_sources_mk.py`. Do not edit `build_support/sources.mk` by hand. Follow [AGENTS.md](../AGENTS.md) for module registration and generated registry/index steps. Do not hand-edit generated registry chains, module names, or the module maturity inventory. Regenerate the maturity inventory with `python3 build_support/gen_module_maturity.py` when changing `x_macros.h` or the maturity manifest. Run the same validator used by the build:

~~~sh
python3 build_support/check_source_manifest.py
~~~

## Reporting verification

In a pull request, list the exact commands run and their outcomes. Separate build success, focused test success, full test success, sanitizer success, and manual checks. If an environment prevented a check, mark it **not run** and explain why; never infer a pass from another check.


## Preserving saved application state

`make clean` removes generated executables, test binaries, and the build directory while preserving saved application state. Use `make clean-state` only when you deliberately intend to delete persisted stores, and back them up first. The `make test` suite runs `tests/test_clean_preserves_state.py` in a temporary sandbox to verify this behavior.
