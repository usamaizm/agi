# Production callers

`production_callers.c` gives caller-less substrates a real
production path without deepening their claims. This page owns
the wiring contract; substrate limits live in their own docs.

## Slice 3: adapter registry, artifact integrity, decision engine

- **Adapter registry** (`adapter_registry.c`): one-shot command
  ingress in `main.c` is invoked through the capability-gated
  registry. Exactly one built-in adapter is registered,
  `stdin_sensory` (capability `PRODUCTION_CALLERS_CAP_INPUT`),
  wrapping the verified harness stdin route. Desktop/browser and
  background adapters are not registered because they do not
  exist; `agi doctor` reports the registry contents and keeps
  reporting them unavailable. If registry construction or invoke
  fails, one-shot handling falls back to direct input and says
  so, as before.
- **Artifact integrity** (`artifact_integrity.c`): `agi doctor`
  computes a SHA-256 digest of the compiled module registry
  listing, registers it as the `compiled_module_registry`
  artifact, and verifies it against an independently recomputed
  digest. There is no stored reference digest, so this proves
  in-process consistency of the integrity machinery, not
  authenticity of the binary.
- **Decision engine** (`decision_engine.c`): `agi doctor` ranks
  interface modes (`one_shot_cli`, `reactor_run`, `desktop`,
  `background_service`) on the single measured criterion
  `implemented`. Desktop and background score a supplied 0
  because they are not implemented. When no mode is implemented
  the recommendation abstains instead of naming an unavailable
  mode.

## Honest limits

- The adapter registry holds one adapter; it is an ingress gate,
  not an integration manager.
- The integrity check has no persistent reference digest and no
  key; it is not authentication.
- The decision ranking uses one binary criterion; it is wiring
  evidence, not a preference model.
