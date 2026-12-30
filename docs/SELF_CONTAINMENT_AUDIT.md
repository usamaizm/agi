# Self-containment audit

> **Dated audit snapshot (2026-12-10 baseline; banner added 2026-12-29).**
> Findings below describe the tree at audit time. Handler counts and
> transport claims have since changed (269/269 fail-closed handlers
> #245, node bus #251, dynamic loading #281); re-verify against current
> source before repeating any finding as current. The policy itself is
> [SELF_CONTAINMENT.md](SELF_CONTAINMENT.md).

**Audit status at audit time: partial; repository-wide compliance was not yet established.**

This report records concrete checks and changes from the self-containment review. It deliberately separates verified build properties from code areas that still need a module-by-module review.

## Build and test prerequisites

The default POSIX build uses a C11 compiler, Make, Python 3 for repository-owned source/generated-file checks, and the platform's math and pthread libraries. The Windows build uses the Visual Studio C/C++ Build Tools and the Windows SDK discovered through the standard Visual Studio installer. No package manager, hosted database, model endpoint, API credential, or external runtime service is required by these build commands.

The build and test path is defined in the root Makefile. The source manifests and generated registry/index files are validated by repository-owned Python scripts. CI now includes a separate Ubuntu job that runs a clean build and the default test suite inside a network-disabled network namespace. This job is the evidence for offline build/test behavior; ordinary hosted CI checkout still requires GitHub Actions infrastructure to obtain the source tree.

## Changes made in this audit

- HTTP, HTTPS, Internet, generic network fetch, socket, TCP, network discovery/transport, I2P, P2P, server, DHCP, IPv6 link-local, camera motion/brightness, and microphone speech-detection APIs that previously pretended to succeed now return named unsupported status codes until a real adapter exists.
- Camera, microphone, speech, and motor lifecycle callbacks no longer invent sensor readings, emit synthetic reward signals, or create random motor plans. The speech helper is explicitly text-only; the motor helper advances only caller-supplied in-memory plans.
- The console I/O module now writes queued output to stdout rather than silently clearing it.
- Transport lifecycle functions no longer fabricate traffic, request counts, connection state, response bodies, or reward signals.
- The IP module is documented in code as storing caller-supplied interface metadata only; it does not inspect or modify operating-system interfaces.
- The registry's default message handler now returns failure instead of reporting success after discarding a message.
- A repository-owned guard checks the unsupported transport contracts during every build and test.
- A focused test exercises the unavailable integration APIs and asserts that they fail explicitly.
- CI adds a network-disabled clean build/test job.

## Remaining repository-wide work

This audit is not a blanket approval of all 273 registered modules or all root-level C files. The repository still contains a large experimental surface. At audit time, project documentation recorded that 268 of 273 registered modules still used the default message handler. *(Superseded: all 269 registered modules have dedicated fail-closed handlers since #245, most state/validate-only.)* Many modules have no dedicated behavioral test; some historical experimental implementations contain stochastic/demo behavior or placeholder state machines.

Every registered module is now explicitly classified in the generated [module maturity inventory](../MODULE_MATURITY.md), with conservative experimental defaults and explicit placeholder labels for known unavailable adapters. That classification is an initial evidence boundary, not a completed behavioral review. Each experimental or placeholder module still needs individual review. Any module that is not genuinely implemented must not be promoted as supported, return fabricated success for an absent integration, or be allowed to masquerade as a production capability. This audit fixes a confirmed family of network-related false-success paths but does not yet resolve every such issue across the repository.

In particular, before claiming full PR #72 compliance, maintainers still need to:

1. inventory every registered module and its real runtime behavior;
2. identify random/demo behavior that is presented as measured state or completed work;
3. isolate or disable unsupported experimental behavior on supported execution paths;
4. add focused tests for supported module contracts and explicit unavailable results for placeholders;
5. verify that all default runtime workflows remain local and do not implicitly access external services; and
6. update the module maturity inventory and system documentation from observed behavior.

## Verification record

The exact commands are defined in `Makefile` and `.github/workflows/ci.yml`. The new offline CI job is authoritative for offline build/test verification. Do not mark this report complete until that job and the full required workflow pass on the final revision, and the remaining module review above is complete.
