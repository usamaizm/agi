# Agent and contributor instructions

Before changing code, read [README.md](README.md), [ASSESSMENT.md](ASSESSMENT.md), [SYSTEM_MAP.md](SYSTEM_MAP.md), [CONTRIBUTOR_PROTOCOL.md](CONTRIBUTOR_PROTOCOL.md), and the relevant subsystem documents. Check current `main`, open PRs/issues, and CI; do not rely on chat history or stale line numbers.

## Project boundary

AGI is an experimental C research prototype and research commons. It is not an AGI system. Source presence, compilation, registration, or a passing component test does not establish a supported cognitive capability.

The assessed main snapshot contains 286 X-macro module registrations, but six are missing state lookup and initializer dispatch: `autonomous`, `complaints`, `counter_factual`, `health`, `theory_of_mind`, and `working_memory`. Port primitives have tests, but production cognitive modules are not integrated through real module-to-module message traffic. The tested `kg_*` triple store is not called directly by the current main application.

See [ASSESSMENT.md](ASSESSMENT.md) for the full audit and [SYSTEM_MAP.md](SYSTEM_MAP.md) for actual call paths.

## Read in this order

1. [ASSESSMENT.md](ASSESSMENT.md) — repository-wide findings and priority order.
2. [SYSTEM_MAP.md](SYSTEM_MAP.md) — entry points, runtime, stores, and persistence.
3. [EVALUATION.md](EVALUATION.md) — what CI/tests actually establish.
4. [ARCHITECTURE.md](ARCHITECTURE.md) — intended invariants and boundaries.
5. [docs/MODULE_CONTRACT.md](docs/MODULE_CONTRACT.md) — maturity and interface requirements.
6. [docs/ERROR_HANDLING.md](docs/ERROR_HANDLING.md) — error convention and rollout gaps.
7. [docs/NERVOUS_SYSTEM.md](docs/NERVOUS_SYSTEM.md) and [docs/COGNITION_UPGRADE.md](docs/COGNITION_UPGRADE.md) — design proposals, not shipped behavior.

## Module integration checklist

A module is not complete because it has a `.c/.h` pair or an X-macro entry. Verify:
1. The source is intentionally included in the correct build target and source manifests agree.
2. The module has a stable identifier, interface, state owner, and lifecycle.
3. Its registry entry has a valid port name and run callback.
4. State lookup returns the correct non-NULL state.
5. Initialization is dispatched exactly once and failure is surfaced.
6. Cleanup releases owned resources safely.
7. Dependencies and permissions are explicit.
8. Focused tests cover success, invalid input, capacity, and failure behavior.
9. An end-to-end test proves the intended production caller/consumer path.
10. Documentation identifies maturity and limitations.

The registry uses hand-written name dispatch in addition to the X-macro inventory. Keep these surfaces consistent and add a parity test; do not assume registration guarantees state lookup or initialization.

## Important implementation traps

- **Port transport is not the production nervous system.** The primitives have tests; production module-to-module sender/handler integration is not established.
- **`kg_*` is not automatically the application's knowledge store.** The triple-store library has focused tests but no direct production caller on assessed main.
- **Knowledge is fragmented.** Flat facts, semantic-web state, cognition-local concepts/relations, and multiple memory stores are separate structures.
- **The application has multiple modes/state owners.** Do not assume `./agi`, `./agi -i`, and `./agi -a` operate on one canonical brain.
- **Cognition input can be processed twice.** The main-branch interactive path perceives input and the cognition cycle re-processes the saved observation; check current PR status before changing this path.
- **Module names overstate maturity.** Safety, ethics, autonomy, consciousness, learning, and self-improvement names are not evidence of those capabilities.
- **Build coverage is broader than test coverage.** `make test` exercises only its declared test binaries and smoke path.
- **Schema syntax is not schema validation.** Main CI currently checks JSON parsing; inspect PR #32 for proposed contract validation.
- **Open PRs are not shipped behavior.** Re-check PRs #32, #33, and #34 before relying on their changes.

## Development workflow

1. Work on a topic branch; do not push directly to `main`.
2. Inspect current code and relevant open work before editing.
3. Make one coherent, reviewable change.
4. Add regression tests for changed behavior.
5. Run relevant tests and report exact commands/results. Never claim an unrun check passed.
6. Update [ASSESSMENT.md](ASSESSMENT.md) and [SYSTEM_MAP.md](SYSTEM_MAP.md) when architecture, supported behavior, persistence, or CI changes.
7. Distinguish implementation, tests, design, and roadmap status.
8. Preserve contributor attribution rules; never infer an agent's identity.
9. Do not commit secrets, credentials, private prompts, conversation transcripts, or personal data.
10. Require human review for security-sensitive, permission-changing, or irreversible behavior.

## Checks

- POSIX: `make` and `make test`.
- Source inventory: `python3 build_support/check_source_manifest.py`.
- Windows build: `build.bat` from a Visual Studio Developer Command Prompt.
- Sanitizers: use the ASan/UBSan flags configured in CI where supported.

If a command cannot run, state why and provide a reproducible handoff.
