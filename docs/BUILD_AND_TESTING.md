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

The default target runs python3 build_support/check_source_manifest.py, which validates source manifests and generated artifacts including the complete module maturity inventory, and python3 build_support/check_self_containment.py, which guards known unsupported integrations against regressing to fabricated success or simulated activity. The build compiles each listed C source into a separate object under `build/obj/`, generates compiler dependency files for included headers, and links those objects into `agi`. Subsequent builds reuse unchanged objects: editing one source recompiles only that translation unit and relinks the executable; editing a header recompiles only translation units that include it. This keeps the source manifest authoritative while avoiding a full 342-file recompilation after every small change. A source-manifest change forces a relink, and changing the Makefile forces affected object files to rebuild. When overriding compiler flags or switching compilers, run `make clean` first so cached objects cannot be reused with incompatible options.

Useful commands:

~~~sh
make test
make check-self-containment
./agi -i
./agi
./agi -a
make clean
~~~

- ./agi -i starts the interactive REPL.
- ./agi starts the event-driven reactor mode.
- ./agi -a starts the separate AGI-mode interaction path. Do not assume it shares all state or persistence behavior with the interactive mode; consult [Persistence](PERSISTENCE.md) and [System map](../SYSTEM_MAP.md).
- make clean removes the executable, declared test binaries, and the state files listed in the Makefile. It is not a general-purpose backup or data migration command.

## Test suite

make test builds and runs the test programs listed in TEST_BINS, followed by the scripted smoke test. The current named test programs are:

- test_knowledge_graph
- test_runtime
- test_kernel
- test_memory
- test_model_provider
- test_ltm_truncated
- test_clock_timer
- test_neuron_synapse
- test_calibration
- test_accumulators
- test_codegen
- test_reactor
- test_router
- test_metacognition
- test_sensors
- test_message_path
- test_checked_alloc
- test_scheduler
- test_unavailable_integrations (explicit unsupported results for unimplemented network, server, camera, microphone, and actuator adapters)
- test_smoke (scripted interactive session)

A passing test establishes only the assertions in that test. Most source files are not directly linked into a dedicated test binary, so a successful full build must not be described as behavioral test coverage for every module. When changing a component without a focused test, add one or provide a reproducible manual/scripted verification and state its limits.

## Windows

From a Visual Studio Developer Command Prompt:

~~~bat
build.bat
~~~

The current Windows CI job validates the source manifests and builds with MSVC. It does not run the POSIX make test suite under Windows.

## Continuous integration

The workflow in .github/workflows/ci.yml currently defines four jobs:

1. **build-and-test (Ubuntu):** JSON syntax-checks the module-manifest and experiment-record schemas, runs make, exercises interactive teaching, reasoning, statistics, provider reporting, save/restart recall, then runs make test and make clean.
2. **sanitizers (Ubuntu):** runs make test with AddressSanitizer and UndefinedBehaviorSanitizer compiler/linker flags.
3. **windows-msvc (Windows):** validates the shared source manifests and runs build.bat.
4. **offline-core (Ubuntu):** performs a clean build and full default test suite inside a network-disabled Linux network namespace. This is the CI evidence for the offline build/test requirement; it does not claim that every experimental module is behaviorally complete.

A green workflow means these jobs passed for that revision. It does not prove that all registered modules work, that optional model integrations are configured, or that research-level capabilities have been achieved.

## Source and generated-file maintenance

When adding, removing, or renaming a root-level .c file, update both build_support/sources.txt and build_support/sources.mk. Follow [AGENTS.md](../AGENTS.md) for module registration and generated registry/index steps. Do not hand-edit generated registry chains, module names, or the module maturity inventory. Regenerate the maturity inventory with `python3 build_support/gen_module_maturity.py` when changing `x_macros.h` or the maturity manifest. Run the same validator used by the build:

~~~sh
python3 build_support/check_source_manifest.py
~~~

## Reporting verification

In a pull request, list the exact commands run and their outcomes. Separate build success, focused test success, full test success, sanitizer success, and manual checks. If an environment prevented a check, mark it **not run** and explain why; never infer a pass from another check.
