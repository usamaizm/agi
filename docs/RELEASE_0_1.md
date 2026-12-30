# AGI 0.1 Research Preview

> **Historical release scope (2026-12-10).** The interactive-terminal
> scope below predates the REPL removal (#248, owner ruling
> 2026-12-20); current launch contract is one-shot commands plus
> `run --mode reactor|autonomous` (see ENTRYPOINT_ARCHITECTURE.md).
> Kept as the 0.1 scope record; do not use as current usage guidance.

AGI 0.1 is a reproducible C11 research preview. It is not a general
intelligence system and does not claim autonomous learning, agency,
self-awareness, or unrestricted self-modification.

## Supported 0.1 scope

- Build and run the local application (at 0.1: interactive terminal; since #248: one-shot commands, plain launch prints status).
- Use exact-match `teach:` rules and bounded knowledge/memory recall.
- Run the canonical knowledge graph and persistence paths.
- Use the reactor and autonomous drivers via explicit `run --mode`.
- Run the provider-neutral model-provider boundary without a hosted provider.
- Use generated module, status, doctor, and integration diagnostics.

## Release acceptance

- [ ] Exact release commit is green on the complete POSIX CI workflow.
- [ ] AddressSanitizer and UndefinedBehaviorSanitizer jobs pass.
- [ ] Windows/MSVC build passes on the exact release commit.
- [ ] Offline build and test job passes.
- [ ] Teach/save/load/restart smoke tests pass (one-shot since #248).
- [ ] Teach and legacy migration records remain `PROPOSED`.
- [ ] Version output is `0.1.0` across every CLI path.
- [ ] State and corruption recovery tests pass.
- [ ] The changelog and limitations are reviewed.
- [ ] A maintainer independently reviews and tags the release candidate.

## Honest limitations

The module registry is an inventory, not a capability guarantee. Most modules
remain experimental or optional. Persistence, reasoning, learning, planning,
and safety components have narrow tested contracts rather than production
guarantees. External actions require separate implementation and approval
before they can be treated as supported.
