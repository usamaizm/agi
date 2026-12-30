# Controlled self-improvement

> **Status (2026-12-29, main `749ea94`): gated RSI substrate implemented;
> end-to-end self-modification remains incomplete.** Landed: proposal loop
> with pre-registered immutable bar and append-only consequence ledger
> (#260), digest-bound executor with held-out scoring and counted
> abstention (#270), OS sandbox subprocess isolation (#276 — process/
> resource limits, not a filesystem/network jail), bounded in-memory
> self-modification with snapshot rollback (#277), automatic rollback on
> verified regression (#272), and the `agi rsi` record-keeping caller
> (#275). Not implemented: candidate source build/integration into shipped
> code, a general evaluation corpus, and knowledge self-promotion —
> promotion machinery remains unbuilt pending the owner's free-being
> ruling. This must not be described as autonomous self-modification of
> the shipped system. See [RSI loop](docs/RSI_LOOP.md) and
> [RSI game plan](docs/RSI_GAMEPLAN.md).

## Goal

Self-improvement is one of AGI's defining design goals. Build an auditable process through which the system can use its knowledge and evaluation results to identify limitations, expose knowledge gaps, propose hypotheses and changes, test them, and incorporate validated improvements. The process must not silently rewrite or promote its trusted runtime.

The intended learning foundation is knowledge-first: preserve observations and claims with provenance, connect evidence and explanations, test predictions, and revise conclusions when warranted. A universal scalar reward is not the definition of learning or progress; reward may remain useful inside a bounded decision algorithm with explicit objectives and measurable feedback.

"Self-improvement" in this repository means measurable improvement to software, knowledge quality, or capability performance under reproducible evaluation. It does not imply consciousness, intrinsic desires, unrestricted autonomy, self-granted authority, or guaranteed general intelligence.

## Improvement loop

1. **Observe:** collect bounded diagnostics, test outcomes, resource measurements, and user-authorized feedback.
2. **Describe:** state the observed limitation with scope, reproduction steps, and confidence.
3. **Hypothesize:** propose one or more changes and explain expected benefits, risks, and possible regressions.
4. **Design an experiment:** define baseline, dataset/fixture, metrics, acceptance thresholds, resource limits, and stop conditions before running.
5. **Isolate:** execute candidate code or models in a disposable workspace/process with no production credentials and no write access to trusted state.
6. **Evaluate:** compare candidate against baseline on fixed tests, adversarial cases, and regression suites. Record negative results.
7. **Critique:** request independent review of the evidence and preserve minority objections in the experiment record.
8. **Review:** require human approval for changes to trusted runtime, permissions, security boundaries, persistence formats, objectives, or external integrations.
9. **Promote:** integrate only a reviewed candidate that meets declared thresholds. Keep versioned artifacts and migration notes.
10. **Monitor and rollback:** compare post-promotion metrics with the baseline and automatically disable or roll back only within explicitly approved policy.

## Documentation

These documents are living records. They are revised through the same propose, review, and merge cycle as code, and updated as evidence accumulates. A documentation change is a proposal until it has been reviewed and merged; superseded statements are corrected in the open, not silently rewritten.

## Experiment record

The proposed version-1 record format is defined in [schemas/experiment-record.schema.json](schemas/experiment-record.schema.json). Every experiment should produce a machine-readable record containing:

- unique experiment and candidate identifiers;
- parent revision and candidate revision/artifact digest;
- hypothesis and expected outcome;
- benchmark/test suite versions and dataset provenance;
- environment and relevant configuration;
- baseline and candidate metrics;
- pass/fail results and known limitations;
- resource consumption and stop-condition events;
- reviewer/approval record;
- final disposition (rejected, needs_revision, approved, or rolled_back).

Never overwrite a failed experiment. Failed and inconclusive results are useful evidence.

## Evaluation discipline

- Prefer deterministic, repeatable tests for core behavior.
- Separate capability metrics from subjective quality judgments.
- Report sample size, variance, and uncertainty where applicable.
- Use held-out tests to reduce overfitting to the promotion benchmark.
- Include regressions, malformed input, resource exhaustion, and dependency failure.
- Compare against a stable baseline, not only against the candidate's previous run.
- Do not turn a benchmark score into a broad claim of intelligence.

## Neutrality and objective integrity

The system must distinguish:
- observed data from inferred conclusions;
- source assertions from independently verified facts;
- user preferences from system constraints;
- optimization metrics from moral or policy judgments;
- uncertainty from absence of evidence.

Objectives and constraints must be explicit, versioned, and attributable. A candidate module cannot grant itself new permissions, alter the evaluation criteria for its own promotion, rewrite the audit trail, or change system-wide objectives. Conflicting objectives should be surfaced for review rather than hidden behind a single score. The standalone [opinion neutrality contract](OPINION_NEUTRALITY.md) is the normative statement of these rules; this section is the summary.

## Safety boundaries

The initial experiment runner should be offline by default, resource-limited, and isolated from production data. Network access, secrets, external actuation, deployment, deletion, permission changes, and modification of trusted runtime require explicit authorization and separate controls.

A proposal is not an applied change. A passing test is not proof of safety. A successful experiment is not approval to deploy.

## Initial implementation sequence

1. Make the current runtime lifecycle, message transport, and module registration reliable.
2. Add a validated module inventory with versions, dependencies, maturity, health, and capability claims.
3. Add deterministic module contract tests and a benchmark result format.
4. Add isolated experiment execution and immutable experiment records.
5. Add a review and promotion workflow with rollback.
6. Only then consider bounded automated scheduling of low-risk experiments.

## Exit criteria

This architecture is implemented only when there are executable tests and code for each claimed stage. Until then, this document is a design contract and roadmap, not a description of existing functionality.

See the [Research Program](docs/RESEARCH_PROGRAM.md) and [Roadmap](ROADMAP.md) for sequencing.
