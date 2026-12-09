# Self-contained repository policy

## Purpose

AGI is intended to be a self-contained intelligence system, not a thin client whose essential operation depends on a hosted model or vendor. A fresh clone must be buildable, testable, and usable for its documented core workflows without requiring an external AI service, hosted API, proprietary account, network service, or unlisted helper tool. This is a system-level architectural requirement, not a preference for individual contributors.

The project may offer integrations with external services, but those integrations must remain optional and must never be silently required by the core build, tests, or documented offline workflows.

## What "self-contained" means

A contributor or user starting from a clean clone must be able to:

1. discover all prerequisites from the repository documentation;
2. build the supported core using the documented standard toolchain;
3. run the core's tests without network access or service credentials;
4. run the documented core workflows without provisioning a remote service;
5. reproduce generated source and metadata using documented, repository-provided commands; and
6. understand which capabilities are local, optional, experimental, or unavailable.

"Self-contained" does not mean that the repository must bundle a compiler, operating system, or every optional model. The portable core targets C11 and must not require POSIX, a particular vendor SDK, or a hosted service. A C11 compiler, Make, Python 3 where required by build scripts, and documented platform SDKs are acceptable development prerequisites. Hardware, operating-system, storage, and synchronization facilities must be accessed through replaceable platform interfaces. Optional local or remote model adapters may extend capabilities but must not become mandatory dependencies of the core.

## Mandatory rules

### 0. Portable core and platform independence

- Keep the core's language baseline at C11 and avoid requiring compiler extensions or later-standard features for core functionality.
- Do not make POSIX, Windows, Zephyr, a filesystem, a network stack, a heap allocator, or a particular processor mandatory for the portable core.
- Define AGI-owned interfaces for clocks, synchronization, allocation, storage, and hardware I/O; provide platform adapters where supported.
- Support bounded/static-memory configurations where practical. Core algorithms must declare resource limits and fail explicitly when capacity is exhausted.
- Keep persistent formats and schemas independent of C structure layout, pointer width, alignment, and host endianness.



### 1. Core must not depend on external services

- Core runtime behavior, the default build, and required tests must not require network access, API keys, hosted databases, model endpoints, telemetry services, or external agent platforms.
- No external service may be contacted implicitly during startup, normal operation, tests, or build.
- External model providers, hosted storage, telemetry, and other integrations must be opt-in adapters with local fallbacks or a clear unavailable status.
- Missing optional credentials or network access must not prevent the supported core from starting or being tested.

### 2. Declare every dependency

- Record build-time, test-time, and runtime dependencies in the repository's canonical documentation and relevant build configuration.
- Distinguish baseline toolchain requirements from optional integrations and developer conveniences.
- Do not rely on globally installed packages, undeclared binaries, environment-specific paths, or tools available only on one contributor's machine.
- Do not require contributors to install a separate agent, editor extension, proprietary utility, or remote development environment to build, test, or contribute.
- If a dependency is introduced, explain why the existing standard library or in-repository implementation is insufficient.

### 3. Tests must work offline

- The default test suite must be deterministic to the extent practical and must not call external services or download fixtures.
- Tests must use local fixtures, temporary directories, and in-process fakes for optional integrations.
- Network-dependent integration tests, if useful, must be separately named and explicitly opt-in; they must not gate the default offline test command.
- CI must include a clean, network-independent core build and test path. Any unavoidable package acquisition must be isolated in setup, pinned/documented, and not performed by the application or test binaries.

### 4. Optional integrations stay optional

- Keep provider-specific code behind explicit interfaces and configuration.
- Provide a useful local behavior or a clear, actionable "not configured" result when an optional integration is absent.
- Never substitute fabricated output, random values, or silent no-ops for a missing integration.
- Do not make a remote service the sole path to a core capability unless the project explicitly changes its self-containment requirement through a documented, reviewed decision.

### 5. Reproducible and inspectable builds

- Build and code-generation steps must be documented, deterministic where practical, and runnable from a clean checkout.
- Generated files must have a canonical in-repository generator and a freshness check where stale output can break correctness.
- Build scripts must fail clearly when prerequisites are missing; they must not silently skip required compilation or tests.
- Do not disable, weaken, or bypass a failing check merely to make a pull request green. Fix the underlying issue or document a narrowly scoped, reviewed exception.
- Avoid downloading or executing remote scripts as part of normal build, test, or runtime commands.

### 6. Keep the supported core honest

- Clearly classify functionality as supported, experimental, optional integration, or placeholder.
- A registered module, interface, configuration flag, or documentation entry is not evidence that a capability is implemented.
- Placeholder modules must return explicit unsupported/unavailable results rather than claim success.
- Documentation must describe the behavior that exists today, not the intended architecture as if it were already implemented.

## Pull request acceptance checklist

Every pull request that changes build, runtime, test, packaging, or integration behavior must address the relevant items below in its description:

- [ ] Does a clean clone still build with only the documented baseline prerequisites?
- [ ] Do the default tests pass without network access, service credentials, or a hosted dependency?
- [ ] Are all new dependencies declared, justified, and available through ordinary documented installation paths?
- [ ] Are external integrations opt-in and isolated from the supported core?
- [ ] Does the feature fail clearly and safely when an optional dependency is absent?
- [ ] Are generated artifacts reproducible, and are freshness checks preserved?
- [ ] Are tests included for the local/offline path and for missing optional configuration?
- [ ] Are documentation and capability claims consistent with the implementation?
- [ ] Were the actual commands and outcomes recorded? Unrun checks must be identified as unrun.

Documentation-only changes should still preserve truthful prerequisite and capability descriptions. A PR that cannot satisfy a relevant item must explain the reason, impact, and mitigation; an unexplained dependency or bypass is not acceptable.

## CI expectations

The required CI path should, as the project grows, validate:

1. clean core build on supported platforms;
2. default offline test suite;
3. sanitizer or equivalent memory/undefined-behavior checks where supported;
4. generated-file freshness;
5. dependency and license inventory for newly introduced third-party code; and
6. absence of accidental network/service requirements in default tests.

Do not claim CI proves offline behavior unless the job actually runs with network access unavailable or otherwise enforces that property. A job that merely happens not to call the network is not proof of network independence.

## Exceptions and changes to this policy

An exception must be explicit in the pull request and recorded in the relevant architecture or build documentation. It must state:

- why the dependency cannot reasonably be avoided;
- which users and workflows are affected;
- why the dependency is not part of the supported core;
- how the core remains usable without it; and
- how the exception can be tested and removed or reconsidered.

Changing the self-containment requirement itself requires a deliberate maintainer decision and a corresponding update to this policy. Convenience alone is not sufficient justification.

## Current compliance status

The implementation audit is tracked in [SELF_CONTAINMENT_AUDIT.md](SELF_CONTAINMENT_AUDIT.md). It is intentionally marked partial until every registered module has been reviewed; passing the offline build/test job is necessary but not sufficient for whole-repository compliance.

## Related guidance

- [Contributing](../CONTRIBUTING.md)
- [Build and test instructions](../README.md#quick-start)
- [Agent instructions and repository traps](../AGENTS.md)
- [Module maturity contract](MODULE_CONTRACT.md)
