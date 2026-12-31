# Substrate production callers (slice 4)

`substrate_callers.c` wires four substrates that previously had only
test callers into the shipped binary. The wrapper exists partly
because `hypothesis_engine.h`'s `Hypothesis` type name collides with
`cognition.h`'s `Hypothesis`; the wrapper header exposes its own
result types and never includes both.

## Commands

- `agi hypothesis evaluate <supports> <refutes> <statement...>` —
  weights in `[0,1]`, zero means no evidence on that side. Prints
  `OPEN`/`SUPPORTED`/`REFUTED`/`MIXED` with the supplied weights.
- `agi learning-evaluator <min_samples> <min_improvement>
  <max_regression> <baseline:candidate>...` — prints
  `HOLD`/`PROMOTE`/`REJECT` with the mean delta. Too few samples is
  `HOLD`; a material regression rejects despite a positive mean.
- `agi reflex <text...>` — fires the canned reflex patterns.
  Substring patterns match on word boundaries only (`hi` does not
  fire inside `this`); no match is a counted abstention in words:
  "no pattern matched (abstained)".
- `agi run --mode <reactor|autonomous>` — the periodic-sensor,
  periodic-agency, and reactor lifecycle now runs through
  `runtime_orchestrator`: components start in order, the reactor
  step blocks as before, and started components stop in reverse
  order, including unwinding on startup failure. Agency wakeup
  failure remains non-fatal. `runtime_orchestrator` now accepts
  NULL callbacks for lifecycle-only or step-only components (at
  least one callback required).

## Honest limits

Hypothesis and learning-evaluator inputs are entirely
caller-supplied and evaluated in-process only. Nothing is
persisted, promoted, or written to the knowledge graph; a
`SUPPORTED` hypothesis or `PROMOTE` decision is a statement about
the supplied numbers, not verified knowledge, and knowledge
promotion remains undecided (PROPOSED only). Reflex responses are
canned pattern matches, not knowledge. These callers make the
substrates reachable and testable in production; they do not
deepen them.
