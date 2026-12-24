# Verified planning execution bridge

## Scope

`planning_executor` connects the existing singleton planning state to the
bounded `TaskExecutor` queue. It is a deliberately narrow, serial vertical
slice: one offered plan step may be queued at a time, executed by a caller
supplied callback, and advanced only after a separate verification callback
returns true.

This is an integration primitive, not an autonomous tool adapter. It does not
create plans from natural language, grant permissions, invoke a shell or
network, or persist execution state.

## Production caller (offer-only)

The one-shot CLI is the production caller: `agi plan <word>` creates a
learning plan and offers its next step through the executor queue
(`planning_executor_offer_next`, no deadline), presenting the step to the
user; `plan status` reports plan/offer state; `plan cancel` cancels the
offered step and its plan (`planning_executor_cancel`). It never
runs a step: plan steps are questions ("Ask what X means.") and no
independent verifier exists there to check an answer, so executing one
would either fabricate verification or fail the plan for not yet knowing.
No action is taken, so no ActionGateway action is claimed; bounded
agency ticks and their gateway-gated internal actions are unchanged, and
the three goal representations (cognition-internal goals/plans, `goal.c`,
the planning singleton) are not unified by this slice.

## Lifecycle

1. `planning_executor_offer_next` asks `planning_next_action` for the next
   active plan step and captures its per-offer token.
2. The step is submitted to the bounded task queue with a deadline and one
   attempt. Re-offering while a task is outstanding is rejected.
3. `planning_executor_run_one` invokes the supplied execution callback.
   A nonzero execution result fails the task without invoking verification.
4. If execution returns zero, the separate verification callback must return
   true. Only then is the task marked successful and the captured planning
   token reported as a successful step outcome.
5. Execution failure, failed verification, or deadline expiry reports a
   failed outcome to planning. Cancellation cancels both the queued task and
   its plan.

A plan step is never advanced merely because it was offered, queued, or
executed. The existing per-offer token check rejects stale, duplicate, and
post-cancellation outcomes.

## Safety and limitations

- Automatic retries are disabled in this bridge. Arbitrary callbacks may have
  side effects, and retrying them without an idempotency contract could repeat
  those effects.
- The verifier is supplied by the embedding application. The bridge cannot
  establish that a verifier is honest or sufficiently independent.
- The task executor has a fixed capacity of 64 task records per instance.
  Terminal records remain available for inspection until the embedding
  application explicitly acknowledges them with `task_executor_forget`;
  queued/running records cannot be forgotten. Forgetting compacts the queue
  and invalidates borrowed pointers returned by `task_executor_get`. Capacity
  exhaustion is reported rather than silently discarding task history.
- Planning state is a process-local singleton. This bridge does not add
  crash recovery, durable traces, parallel scheduling, or cross-process
  execution.
- The callbacks are not automatically routed through the ActionGateway.
  Embedders must enforce their own permission and isolation boundary; no
  external action capability is granted by this module.

## Verification

`tests/test_planning_executor.c` covers verified success, unverified
execution, execution failure without retry, deadline expiry, cancellation,
queue exhaustion, refusal to forget outstanding work, and reclamation of
terminal planner tasks. `tests/test_runtime_services.c` covers explicit
acknowledgement/reclamation of terminal task records and refusal to forget
queued work. These are deterministic contract tests, not evidence of general
task-solving ability.

## Unified goal view (read-only groundwork)

`goal_view.c`/`goal_view.h` report all three goal representations —
cognition `CognGoal` entries, planning `learning_plan` entries, and
goal-module `Goal` entries — in one read-only view. Each entry is
tagged with its source, source index, and raw status; the unified
status is a vocabulary mapping only (cognition's rejected stays
rejected, unknown raw values stay unknown). Progress is reported
only where a source stores it (goal module) and is -1 elsewhere,
never derived from plan steps. A NULL source is absent, distinct
from an empty present store. Nothing is migrated, merged,
deduplicated, or mutated, and no production caller uses the view
yet; it is groundwork for unification, not unification itself.
`tests/test_goal_view.c` pins exact reporting and non-mutation.

## Canonical goal record (migration path)

`goal_record.c`/`goal_record.h` migrate a collected `goal_view`
into one canonical record per distinct goal text. Identical text
across sources merges with every provenance kept; status
disagreement sets `status_conflict` (terminal states outrank
active/pending for the canonical status) instead of being dropped.
Priority is the max reported; progress/steps are carried only
where reported, never derived. Migration is deterministic and
idempotent and mutates no legacy store. This is the migration
path toward a single goal store; legacy stores still exist and
no production caller uses the record set yet.
`tests/test_goal_record.c` pins merge, conflict, and idempotence.
