# Active learning and experiment runner

`agi experiment <subject> <predicate> <object> <0/1 outcomes>` is the
production caller for `active_learning` and `experiment_runner`
(carried as unregistered substrates until the integrated module set
lands; registry count unchanged).

- Candidates seed from PROPOSED/DISPUTED knowledge-graph assertions
  only; the named triple is added at belief 0.5 if not seeded.
- The experiment is pre-registered before any trial is recorded:
  minimum = maximum = number of outcomes, success threshold 0.5.
- Outcomes are caller-observed trial results (`1`/`0`); the caller
  invents none and executes no trial itself.
- Verdicts use the Wilson 95% interval: supported/refuted writes
  exactly one PROPOSED assertion (refuted as the `NOT <predicate>`
  twin); inconclusive is a counted abstention and writes nothing.
- Nothing is accepted or promoted; promotion remains gated on the
  owner's free-being ruling. State is in-process per invocation.
