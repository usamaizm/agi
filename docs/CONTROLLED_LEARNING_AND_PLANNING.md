# Controlled learning and bounded planning — Stage D/E tranche 1

**Status:** implementation proposal and safety contract, authorized for implementation by the project owner on 2026-12-09. This is a staged implementation, not milestone acceptance.

## Dependency and scope

This work is based on main `2449d93`, which includes merged Milestone C (partial). Milestones A/B acceptance and Milestone C review remain independent gates. The PR must remain draft until those dependencies and independent review are resolved.

This tranche deliberately implements safe, inspectable foundations for D and E. It does not claim durable generalized learning or autonomous agency.

## D — controlled adaptation

### Learning signal

A learning update requires an explicit supervised target supplied by a caller. An experience/reward value alone is not a validated learning signal; stored reward values are bounded to [-1,1] and are not interpreted as commands. The first supported task is a bounded binary linear pattern classifier with finite inputs and a target in [0,1].

### Update boundary

- Training is explicit; module ticks never train, decay, or emit control actions. Skill practice increments an audit counter only and does not infer proficiency or mastery.
- The learning rate is finite and bounded; weights and bias are clamped to [-1,1].
- Invalid/non-finite input, target, or rate is rejected without changing model state.
- A checkpoint captures weights, bias, training accuracy, and sample count, and can restore that complete pattern state; checkpoint restore is explicit.
- Evaluation uses paired baseline/candidate measurements. Promotion requires the minimum sample count, the configured mean improvement, and no per-case regression worse than the configured tolerance. A mean cannot hide a catastrophic regression.
- The pattern's stored accuracy is in-sample running correctness, and the legacy overall-accuracy field is only the fraction of rewards above 0.5; neither is a held-out capability metric. Evaluation does not itself mutate or deploy a model. A caller records the decision and obtains human review before treating a candidate as trusted.
- `tests/test_learning_control.c` includes a deterministic held-out interpolation smoke check for the linear classifier (endpoint training examples, interior test values, and an irrelevant varying feature). It asserts improvement over the untrained baseline, but is deliberately a tiny synthetic sanity check—not a benchmark suite, transfer result, or evidence of general learning.

### Retention and poisoning limits

This tranche retains the existing bounded in-memory experience buffer. It does not accept untrusted external reward streams, persist model parameters, or automatically promote a candidate. Inputs and targets must come from an explicitly identified caller. A later tranche must add provenance-bearing prediction/outcome records, held-out datasets, replay, and durable versioned checkpoints before capability claims.

## E — bounded goal and plan lifecycle

- Goals have explicit pending, active, completed, failed, and cancelled lifecycle states. A caller creates goals; initialization does not seed self-improvement objectives.
- At most one goal is active. A module tick may select the next explicitly created pending goal, but it cannot complete, fail, cancel, or change its priority.
- Progress is a bounded observation, not proof of completion. Only an explicit caller-reported outcome changes the goal to completed, failed, or cancelled.
- Plans have explicit active, completed, failed, and cancelled lifecycle states.
- A plan step is a proposal. Reading the next action does not mark it complete or advance it; an outcome is accepted only when it carries the per-offer token of the currently outstanding offer for that plan. A stale, duplicate, wrong-plan, wrong-step, or post-cancel outcome is rejected without any state change.
- Only an explicit step-result call advances the plan. Failure leaves the step visible and marks the plan failed; cancellation is terminal.
- Completion is based only on explicit caller-reported outcomes, never inferred from elapsed time, semantic familiarity, reward, or module ticks.
- Plans are bounded by existing fixed capacities. Empty/overlong descriptions and invalid transitions are rejected.
- The existing goal module's automatic reward emissions, time-based completion, and metric-driven priority changes are disabled. This tranche does not execute shell, network, filesystem, or other external actions. Existing `action_gateway` remains the only supported route for an execution integration; it must be configured with permission, sandbox policy, and approval state. No planner may bypass it.
- No self-modification, permission changes, objective changes, or autonomous approval are introduced.

## Verification and acceptance

Focused tests must cover positive and negative feedback, finite/range validation, checkpoint/rollback, per-case regression rejection, plan proposal without implicit advancement, explicit success/failure, cancellation, terminal-state enforcement, per-offer token correlation (stale/duplicate/wrong-plan/wrong-step/post-cancel rejections with state unchanged), and capacity limits.

The repository local build/test pause remains in force. Do not run local builds/tests. GitHub CI is the verification route. Report each CI job and exact tested commit. CI success does not substitute for independent review or project-owner acceptance.

## Explicit non-goals

No neural-network training, reinforcement-learning policy deployment, model-provider dependency, network access, autonomous external action, self-modifying code, automatic promotion, or AGI capability claim. Stage D/E remain partial until held-out end-to-end evaluations and independent review demonstrate the roadmap acceptance criteria.
