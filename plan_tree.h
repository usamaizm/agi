#ifndef PLAN_TREE_H
#define PLAN_TREE_H

/*
 * plan_tree — hierarchical planning depth (lane BA).
 *
 * The flat planner (planning.c) holds at most MAX_PLAN_STEPS (8)
 * linear steps for one target word, with no subgoals, no ordering
 * modes, no cost model, and one failed step failing the whole plan.
 * This slice adds the missing depth beside it, HTN-style:
 *
 *  - A goal decomposes into ordered (SEQUENCE) or unordered
 *    (PARALLEL) children, recursively, to PLAN_TREE_MAX_DEPTH.
 *    Primitive TASK nodes are the only executable leaves; an
 *    unexpanded GOAL is never offered as work.
 *  - Readiness is derived, not asserted: a task is ready only when
 *    every ancestor is live and, under a SEQUENCE parent, every
 *    earlier sibling subtree is DONE. Parallel siblings are ready
 *    independently.
 *  - Outcomes roll up: a goal is DONE only when every live child
 *    is DONE; a failed child fails its ancestors (a sequence cannot
 *    proceed past it, a parallel goal cannot claim completion).
 *  - Failure is recoverable by replanning, not by erasing history:
 *    plan_tree_replan supersedes a FAILED subtree (retained, counted,
 *    never offered again) and attaches a fresh alternative under
 *    the same parent, bounded by a replan budget fixed at init.
 *  - Cost is explicit: every task carries a positive estimated
 *    cost; remaining cost sums live leaves, critical-path cost
 *    sums SEQUENCE children and takes the max over PARALLEL ones,
 *    and progress is cost-weighted per mille, never node-count
 *    theatre.
 *
 * Infrastructure beside planning/node_bus, not a registered stock
 * module; no production caller yet. Fail-closed: invalid, duplicate,
 * oversize, too-deep, or state-inconsistent input rejects with the
 * tree untouched; nothing is truncated or guessed. Executing a
 * task, verifying its outcome, and deciding a replan are the
 * caller's job — this module records structure and consequences.
 */

#include <stddef.h>
#include <stdint.h>

#define PLAN_TREE_MAX_NODES 256
#define PLAN_TREE_MAX_DEPTH 16
#define PLAN_TREE_NAME_MAX 64

typedef enum {
    PLAN_TREE_OK = 0,
    PLAN_TREE_ERR_INVALID = -1,
    PLAN_TREE_ERR_DUPLICATE = -2,
    PLAN_TREE_ERR_NOT_FOUND = -3,
    PLAN_TREE_ERR_FULL = -4,
    PLAN_TREE_ERR_STATE = -5,
    PLAN_TREE_ERR_DEPTH = -6,
    PLAN_TREE_ERR_BUDGET = -7
} PlanTreeResult;

typedef enum { PLAN_NODE_GOAL = 1, PLAN_NODE_TASK } PlanNodeKind;
typedef enum { PLAN_ORDER_SEQUENCE = 1, PLAN_ORDER_PARALLEL } PlanOrder;
typedef enum {
    PLAN_NODE_PENDING = 0,
    PLAN_NODE_DONE,
    PLAN_NODE_FAILED,
    PLAN_NODE_SUPERSEDED
} PlanNodeStatus;

typedef struct {
    char name[PLAN_TREE_NAME_MAX];
    PlanNodeKind kind;
    PlanOrder order; /* children ordering; meaningful for GOAL */
    PlanNodeStatus status;
    int parent;      /* node id, -1 for root */
    int depth;       /* root = 0 */
    uint32_t cost;   /* TASK: positive estimate; GOAL: 0 (derived) */
    uint32_t attempts;
} PlanNode;

typedef struct {
    PlanNode nodes[PLAN_TREE_MAX_NODES];
    int node_count;
    int root; /* -1 until plan_tree_create_root */
    uint32_t max_replans;
    uint32_t replans_used;
    uint32_t outcomes_recorded;
} PlanTree;

typedef struct {
    int nodes;
    int goals;
    int tasks;
    int pending;
    int done;
    int failed;
    int superseded;
    int ready;          /* executable tasks right now */
    int unexpanded;     /* live goals with no live children */
    int max_depth;
    uint32_t remaining_cost;     /* sum of live, not-done task costs */
    uint32_t critical_path_cost; /* sequence sum / parallel max */
    int progress_permille;       /* cost-weighted done / live total */
} PlanTreeStats;

/* max_replans is the lifetime replan budget; it cannot be raised
 * later (no API moves it), so failure recovery stays bounded. */
void plan_tree_init(PlanTree *tree, uint32_t max_replans);

/* Create the single root goal. Second root rejects. */
int plan_tree_create_root(PlanTree *tree, const char *name,
                          PlanOrder order, int *out_id);

/* Decompose a live, pending GOAL. TASK parents reject (primitive),
 * done/failed/superseded parents reject, duplicate sibling names
 * reject, depth beyond PLAN_TREE_MAX_DEPTH rejects. A TASK needs
 * cost > 0; a GOAL needs cost == 0 (its cost is derived). */
int plan_tree_add_child(PlanTree *tree, int parent_id, const char *name,
                        PlanNodeKind kind, PlanOrder order,
                        uint32_t cost, int *out_id);

const PlanNode *plan_tree_node(const PlanTree *tree, int id);

/* Derived readiness of one node: 1 ready task, 0 not ready,
 * negative PlanTreeResult on invalid id. */
int plan_tree_is_ready(const PlanTree *tree, int id);

/* Next ready task, deterministic: shallowest sequence position
 * first (lowest id among ready tasks). Returns PLAN_TREE_OK and
 * sets *out_id, or PLAN_TREE_ERR_STATE when nothing is ready
 * (complete, failed, blocked on an unexpanded goal, or empty) —
 * abstention is reported, never a guessed step. *out_id untouched
 * on error. */
int plan_tree_next(const PlanTree *tree, int *out_id);

/* All ready tasks, ascending id. Returns count written (<= cap),
 * or negative on invalid arguments. Truncation is visible: compare
 * with stats.ready. */
int plan_tree_ready_set(const PlanTree *tree, int *out_ids, int cap);

/* Record an externally verified outcome for a ready TASK only.
 * Success marks it DONE and rolls completion up; failure marks it
 * FAILED and fails every live ancestor. A non-ready, goal, done,
 * failed, or superseded node rejects with the tree untouched, so
 * a stale outcome can never be applied twice. */
int plan_tree_mark_result(PlanTree *tree, int id, int succeeded);

/* Replan a FAILED node: supersede its whole subtree (retained for
 * audit, excluded from readiness/cost/progress), revive failed
 * ancestors to PENDING, and attach one fresh alternative child
 * under the failed node's parent (or as a new root child set when
 * the root itself failed: the alternative becomes the new root).
 * Consumes one replan from the init budget; exhausted budget
 * rejects with the tree untouched. The alternative is a GOAL to
 * decompose further or a TASK with cost > 0. */
int plan_tree_replan(PlanTree *tree, int failed_id, const char *alt_name,
                     PlanNodeKind alt_kind, PlanOrder alt_order,
                     uint32_t alt_cost, int *out_id);

int plan_tree_stats(const PlanTree *tree, PlanTreeStats *out);

/* Deterministic digest over live and superseded structure/status;
 * identical construction order gives identical digest. */
uint64_t plan_tree_digest(const PlanTree *tree);

#endif
