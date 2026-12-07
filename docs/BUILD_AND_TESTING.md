# Build, run, and test

This page documents the commands and CI checks defined by the repository's
current Makefile, build.bat, and .github/workflows/ci.yml. If those files
change, update this page in the same pull request.

## Requirements

- POSIX build: C11 compiler (GCC or Clang), GNU Make, Python 3, and pthreads.
- Windows build: Visual Studio C++ Build Tools / MSVC and Python 3.
- The POSIX link step uses `-lm -pthread` by default.

## POSIX build

From the repository root:

```sh
make
```

The default target runs `build_support/check_source_manifest.py`, which
validates the source manifests and generated registry/maturity artifacts, and
`build_support/check_self_containment.py`, which guards known unsupported
integrations against fabricated success or simulated transport activity. The
build then compiles the listed C sources into the `agi` executable.

Useful commands:

```sh
make test
make check-self-containment
./agi -i
./agi
./agi -a
make clean
make clean-state
```

- `./agi -i` starts the interactive REPL.
- `./agi` starts the event-driven reactor mode.
- `./agi -a` starts the separate AGI-mode interaction path. The `-i`,
  `-a`, and `think.c` paths share the canonical cognition singleton; all
  application modes save through the state manager on exit. See
  [Persistence](PERSISTENCE.md) and [System map](../SYSTEM_MAP.md).
- `make clean` removes the executable, declared test binaries, and build
  directory. It preserves saved application state.
- `make clean-state` is explicitly destructive: it removes the known
  persisted application files. Back up data before using it. A custom
  calibration persistence path is not removed.

## Test suite

`make test` builds and runs the 33 component-test binaries listed in
`TEST_BINS`, then runs the scripted interactive smoke test and the
sandboxed `test_clean_preserves_state.py` regression script.

The component tests cover:

- `test_knowledge_graph`, `test_runtime`, `test_kernel`,
  `test_memory`, `test_model_provider`, `test_ltm_truncated`
- `test_clock_timer`, `test_neuron_synapse`, `test_calibration`,
  `test_accumulators`, `test_codegen`, `test_reactor`
- `test_router`, `test_metacognition`, `test_sensors`,
  `test_message_path`, `test_checked_alloc`, `test_scheduler`
- `test_unavailable_integrations`, `test_truthful_diagnostics`,
  `test_diagnostics`, `test_research_modules`, `test_runtime_services`
- `test_evidence_decision`, `test_resilience_primitives`,
  `test_final_foundations`, `test_bus_fabric`, `test_attention`
- `test_reasoning`, `test_safety`, `test_state_manager`,
  `test_cognition_persistence`, `test_harness`

A passing test establishes only the assertions in that test. Many source files
are not directly linked into a dedicated test binary, so a successful full
build must not be described as behavioral coverage for every module. When
changing a component without a focused test, add one or provide reproducible
manual/scripted verification and state its limits.

## Windows

From a Visual Studio Developer Command Prompt:

```bat
build.bat
```

The current Windows CI job validates the shared source manifests and builds
with MSVC. It does not run the POSIX `make test` suite under Windows.

## Continuous integration

The workflow in `.github/workflows/ci.yml` defines seven jobs:

1. **build-and-test (Ubuntu):** installs the pinned JSON Schema validator,
   validates schemas and representative records, builds, exercises interactive
   teaching/reasoning/statistics/persistence and the honest safety display,
   runs `make test`, then removes build artifacts.
2. **offline-core (Ubuntu):** performs a clean build and full default test
   suite inside a network-disabled Linux network namespace.
3. **sanitizers (Ubuntu):** runs the component tests with AddressSanitizer and
   UndefinedBehaviorSanitizer.
4. **windows-msvc (Windows):** validates shared source manifests and runs
   `build.bat`.
5. **focused-message-path (Ubuntu):** builds and runs the message-path test
   normally and under sanitizers.
6. **evaluation-runner (Ubuntu):** tests the deterministic evaluation-suite
   runner with the pinned schema validator.
7. **focused-bus-fabric (Ubuntu):** builds and runs the bus/fabric test
   normally and under sanitizers.

A green workflow means these jobs passed for that exact revision. It does not
prove that all registered modules work, that optional model integrations are
configured, or that research-level capabilities have been achieved.

## Source and generated-file maintenance

When adding, removing, or renaming a root-level `.c` file, update both
`build_support/sources.txt` and `build_support/sources.mk`. Follow
[AGENTS.md](../AGENTS.md) for module registration and generated registry/index
steps. Do not hand-edit generated registry chains, module names, or the module
maturity inventory. Run the same validator used by the build:

```sh
python3 build_support/check_source_manifest.py
```

## Reporting verification

In a pull request, list the exact commands run and their outcomes. Separate
build success, focused test success, full test success, sanitizer success, and
manual checks. If an environment prevented a check, mark it **not run** and
explain why; never infer a pass from another check.
