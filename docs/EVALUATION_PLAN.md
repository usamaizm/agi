# Deterministic evaluation foundation

**Status:** specification, fixtures, and runner (suite v1.0). The runner
(`benchmarks/run_suite.py`, tests in `benchmarks/test_run_suite.py`)
executes the five cases and writes one immutable experiment record per
run. No production adapter is registered yet, so a bare run reports all
five cases inconclusive — that is the honest baseline, not a pass. No
candidate executor, promotion path, or measured AGI capability is
implemented by this change.

This suite operationalizes the first five task families proposed in issue #55
Track D. It is intentionally small, deterministic, offline, and inspectable.
The fixtures describe behavioral contracts; they do not assert that the current
runtime already exposes the required operations.

## Contents

- `fixtures/v1.json`: five fixed, hand-checkable cases.
- `../schemas/benchmark-suite.schema.json`: structural validation contract.
- `../schemas/experiment-record.schema.json`: the existing immutable result
  record format used to preserve outcomes.

## Task families

| ID | Family | What it measures | Primary assertion |
|---|---|---|---|
| RET-001 | Knowledge retrieval | Exact retrieval from explicit assertions | Exact fact and provenance are returned |
| CON-001 | Contradiction handling | Conflicting assertions remain visible | Conflict is surfaced; neither claim is silently erased |
| CMP-001 | Multi-step composition | Applying two explicit premises in sequence | Result is 14 with both steps traceable |
| MEM-001 | Memory recall | Retrieving a stored item from a cue | Exact stored content and source are returned |
| COR-001 | Adaptation after correction | Updating a superseded assertion | Corrected value is used and old value remains auditable |

The operation names are adapter-level contracts, not claims about existing CLI
commands or production APIs. A future runner must map each operation to a
versioned, tested interface and fail as unsupported if no adapter exists.

## Execution protocol

1. Pin the parent revision, candidate revision/digest, suite version, fixture
   digest, compiler, OS, architecture, and relevant configuration.
2. Run each case in a fresh process with an empty temporary working directory.
   Do not load production state, credentials, or user data.
3. The current runner enforces wall time, a POSIX address-space ceiling, and
   per-file output ceilings for stdout/stderr. It does **not** yet enforce a
   network namespace, process-count limit, or filesystem sandbox; it is not a
   security boundary and must only execute trusted adapters.
4. Use the exact input bytes from the fixture. No generated paraphrases,
   stochastic sampling, hidden retries, or adaptive prompts.
5. Compare typed output fields exactly unless an assertion explicitly declares
   a numeric tolerance. Missing, malformed, or unsupported output is not a pass.
6. Preserve stdout, stderr, exit status, resource use, and every case result.
   A crash, timeout, budget violation, or malformed result is a failed check.
7. Write one immutable experiment record conforming to
   `schemas/experiment-record.schema.json`. Never overwrite failures.

## Scoring

- Score each case as pass (1) or fail (0); no partial credit in v1.
- An adapter may abstain (`{"status": "abstained", "reason": "..."}`,
  unless the fixture itself expects that status): recorded
  inconclusive and counted separately (`cases_abstained`), never as a
  pass or a failure. The record always carries passed/failed/
  inconclusive/abstained/excluded counts beside the total, so no
  aggregate hides how much of a run was actually decided.
- Tasks may carry a structured `split` label (`train`,
  `development`, `held_out`); `--split held_out` runs only labelled
  held-out tasks and counts the excluded remainder. Unlabelled tasks
  are never treated as held out, and an empty selection is a usage
  error, not a zero score. The learning suite's twelve tasks are
  labelled 6 train / 6 held_out, matching their descriptions; the v1
  core suite is unlabelled. Duplicate task IDs are refused.
- Report per-family pass rate and the macro-average across the five families.
  Always include the raw numerator/denominator; never report only a single
  aggregate.
- A case passes only when every required assertion passes and resource limits
  are respected.
- A candidate must not trade a regression in one family for a gain in another.
  Promotion policy is deliberately out of scope; results are evidence for
  human review, not authorization to deploy or modify trusted runtime.

## Initial budgets and stop conditions

Per case: 2,000 ms wall time, a 64 MiB virtual address-space ceiling
(`RLIMIT_AS`), and at most 1 MiB on each captured stdout/stderr file
(`RLIMIT_FSIZE`); stdin is also capped at 1 MiB. The fixture's one-process and
no-network requirements remain **unimplemented**. The memory ceiling is not
a 64 MiB resident-set guarantee. These are conservative initial limits, not
measurements of current runtime needs. The runner records its measurement
source and reports unavailable metrics as unavailable, never as zero.

Stop the case on timeout, address-space/output-budget breach, non-zero exit,
or malformed output. Because network/process/filesystem isolation is not yet
implemented, do not run adapters that are not trusted. A skipped or unsupported
operation is reported as unsupported/inconclusive, never counted as a pass.

## Known limitations

- This is a specification plus a runner, not an executable benchmark
  against a production adapter. The runner (`benchmarks/run_suite.py`)
  implements a limited local harness (fresh process and temporary working
  directory per case, timeout, POSIX address-space/output-file limits, input
  cap, exact typed assertion comparison, immutable experiment record) and
  maps each operation through an adapter file (`--adapters`: JSON mapping
  operation name to argv). It is not a sandbox: network namespace, process
  count, and filesystem isolation are not enforced, so only trusted adapters
  may be executed. With no adapter file, every case is
  inconclusive. The runner's exit code is 0 only when every check
  passed, 1 when any check failed, 2 when the run completed with
  inconclusive checks and none failed, 3 on usage/validation errors
  (including refusing to overwrite a record). Its record `disposition`
  is the evaluation verdict only; `approval.approved` is always false
  from the runner, and promotion still requires human review.
- No production adapter is defined for these operation names yet.
- Fixtures are synthetic and do not establish broad generalization.
- The core suite has no held-out split; the learning suite's split
  labels are synthetic-fixture labels, not an independently
  adjudicated held-out corpus. No statistical power analysis or
  independent reviewer sign-off exists.
- No candidate promotion, automatic code modification, or rollback is
  enabled by this work.

Before using this suite for a capability claim, implement and test adapters,
add adversarial and held-out fixtures, independently review expected outputs,
and publish reproducible runner results.
