# Hierarchical plan tree (lane BA)

`plan_tree.c/.h` adds planning depth beside the flat planner.
`planning.c` holds at most 8 linear steps for one target word, with
no subgoals, ordering modes, or cost model, and one failed step
fails the whole plan. The plan tree is the HTN-style complement:

- A goal decomposes recursively (depth ≤ 16, ≤ 256 nodes) into
  SEQUENCE children (each subtree must finish before the next is
  ready) or PARALLEL children (ready independently). Primitive
  TASK nodes are the only executable leaves; an unexpanded goal
  is reported as such, never offered as work.
- Readiness is derived from ancestors and sequence position, not
  asserted by the caller. `plan_tree_next` abstains
  (`PLAN_TREE_ERR_STATE`) when nothing is ready — complete,
  failed, or blocked — rather than guessing a step.
- Outcomes roll up: a goal completes only when every live child
  completes; a failed child fails its ancestors. Outcomes for
  non-ready nodes reject with the tree untouched, so a stale
  result cannot be applied twice.
- Failure is recoverable by replanning within a budget fixed at
  init: the failed subtree is superseded (retained for audit,
  excluded from readiness/cost/progress, never offered again),
  failed ancestors revive, and a fresh alternative attaches under
  the same parent. Exhausted budget rejects fail-closed.
- Cost is explicit: tasks carry positive estimated cost, goals
  derive theirs. Remaining cost sums live leaves; critical-path
  cost sums SEQUENCE children and takes the max over PARALLEL
  ones; progress is cost-weighted per mille.

Honest limits: infrastructure beside `planning`/`node_bus`, not a
registered stock module, and **no production caller yet** — the
one-shot CLI still uses the flat offer-only executor. Executing a
task, verifying its outcome, choosing decompositions, and deciding
to replan remain caller responsibilities; there is no search over
alternative decompositions, no persistence, and no integration
with `goal_record`/`knowledge_base` in this slice. Those are the
follow-on slices that turn depth into behaviour.
