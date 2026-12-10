# AGI 0.1 Research Preview

AGI 0.1 is a reproducible C11 research preview. It is not a general
intelligence system and does not claim autonomous learning, agency,
self-awareness, or unrestricted self-modification.

## Supported 0.1 scope

- Build and run the local interactive terminal.
- Use exact-match `teach:` rules and bounded knowledge/memory recall.
- Run the canonical knowledge graph and persistence paths.
- Use the terminal, reactor, and explicitly unavailable autonomous modes.
- Run the provider-neutral model-provider boundary without a hosted provider.
- Use generated module, status, doctor, and integration diagnostics.

## Release acceptance

- [ ] Exact release commit is green on the complete POSIX CI workflow.
- [ ] AddressSanitizer and UndefinedBehaviorSanitizer jobs pass.
- [ ] Windows/MSVC build passes on the exact release commit.
- [ ] Offline build and test job passes.
- [ ] Interactive teach/save/load/restart smoke tests pass.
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
