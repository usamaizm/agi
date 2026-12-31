#include "../plan_tree.h"

#include <stdio.h>
#include <string.h>

static int failures;
#define CHECK(cond) do { if (!(cond)) { \
    printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond); failures++; } } while (0)

int main(void) {
    static PlanTree tree;
    PlanTreeStats stats;
    int root = -1, id = -1;

    /* Empty tree abstains, never guesses a step. */
    plan_tree_init(&tree, 2);
    CHECK(plan_tree_next(&tree, &id) == PLAN_TREE_ERR_STATE);
    CHECK(id == -1);
    CHECK(plan_tree_create_root(&tree, "", PLAN_ORDER_SEQUENCE, &root)
          == PLAN_TREE_ERR_INVALID);
    CHECK(plan_tree_create_root(&tree, "finish-agi", PLAN_ORDER_SEQUENCE,
                                &root) == PLAN_TREE_OK);
    CHECK(plan_tree_create_root(&tree, "again", PLAN_ORDER_SEQUENCE, &id)
          == PLAN_TREE_ERR_STATE);

    /* Unexpanded goal is not work. */
    CHECK(plan_tree_next(&tree, &id) == PLAN_TREE_ERR_STATE);
    CHECK(plan_tree_stats(&tree, &stats) == PLAN_TREE_OK);
    CHECK(stats.unexpanded == 1 && stats.ready == 0);

    /* Decompose: sequence root -> [design(parallel), ship(task)] */
    int design = -1, ship = -1, research = -1, prototype = -1;
    CHECK(plan_tree_add_child(&tree, root, "design", PLAN_NODE_GOAL,
                              PLAN_ORDER_PARALLEL, 0, &design)
          == PLAN_TREE_OK);
    CHECK(plan_tree_add_child(&tree, root, "ship", PLAN_NODE_TASK,
                              PLAN_ORDER_SEQUENCE, 10, &ship)
          == PLAN_TREE_OK);
    CHECK(plan_tree_add_child(&tree, root, "ship", PLAN_NODE_TASK,
                              PLAN_ORDER_SEQUENCE, 1, &id)
          == PLAN_TREE_ERR_DUPLICATE);
    CHECK(plan_tree_add_child(&tree, design, "research", PLAN_NODE_TASK,
                              PLAN_ORDER_SEQUENCE, 30, &research)
          == PLAN_TREE_OK);
    CHECK(plan_tree_add_child(&tree, design, "prototype", PLAN_NODE_TASK,
                              PLAN_ORDER_SEQUENCE, 10, &prototype)
          == PLAN_TREE_OK);
    /* Primitive tasks cannot decompose; cost rules fail closed. */
    CHECK(plan_tree_add_child(&tree, ship, "sub", PLAN_NODE_TASK,
                              PLAN_ORDER_SEQUENCE, 1, &id)
          == PLAN_TREE_ERR_STATE);
    CHECK(plan_tree_add_child(&tree, root, "free", PLAN_NODE_TASK,
                              PLAN_ORDER_SEQUENCE, 0, &id)
          == PLAN_TREE_ERR_INVALID);
    CHECK(plan_tree_add_child(&tree, root, "priced-goal", PLAN_NODE_GOAL,
                              PLAN_ORDER_SEQUENCE, 5, &id)
          == PLAN_TREE_ERR_INVALID);
    CHECK(plan_tree_add_child(&tree, 999, "ghost", PLAN_NODE_TASK,
                              PLAN_ORDER_SEQUENCE, 1, &id)
          == PLAN_TREE_ERR_NOT_FOUND);

    /* Parallel children both ready; sequence successor blocked. */
    int ready[4];
    CHECK(plan_tree_ready_set(&tree, ready, 4) == 2);
    CHECK(ready[0] == research && ready[1] == prototype);
    CHECK(plan_tree_is_ready(&tree, ship) == 0);
    CHECK(plan_tree_next(&tree, &id) == PLAN_TREE_OK && id == research);
    /* Blocked task outcome rejects, tree untouched. */
    uint64_t before = plan_tree_digest(&tree);
    CHECK(plan_tree_mark_result(&tree, ship, 1) == PLAN_TREE_ERR_STATE);
    CHECK(plan_tree_digest(&tree) == before);

    /* Cost: remaining sums leaves, critical path maxes parallel. */
    CHECK(plan_tree_stats(&tree, &stats) == PLAN_TREE_OK);
    CHECK(stats.remaining_cost == 50);
    CHECK(stats.critical_path_cost == 40); /* max(30,10) + 10 */
    CHECK(stats.progress_permille == 0);
    CHECK(stats.max_depth == 2);

    /* Complete design branch; progress is cost-weighted. */
    CHECK(plan_tree_mark_result(&tree, research, 1) == PLAN_TREE_OK);
    CHECK(plan_tree_mark_result(&tree, research, 1)
          == PLAN_TREE_ERR_STATE); /* no double-apply */
    CHECK(plan_tree_stats(&tree, &stats) == PLAN_TREE_OK);
    CHECK(stats.progress_permille == 600); /* 30/50 */
    CHECK(plan_tree_node(&tree, design)->status == PLAN_NODE_PENDING);
    CHECK(plan_tree_mark_result(&tree, prototype, 1) == PLAN_TREE_OK);
    CHECK(plan_tree_node(&tree, design)->status == PLAN_NODE_DONE);
    CHECK(plan_tree_is_ready(&tree, ship) == 1);

    /* Failure rolls up and blocks; replan supersedes, revives. */
    CHECK(plan_tree_mark_result(&tree, ship, 0) == PLAN_TREE_OK);
    CHECK(plan_tree_node(&tree, root)->status == PLAN_NODE_FAILED);
    CHECK(plan_tree_next(&tree, &id) == PLAN_TREE_ERR_STATE);
    int ship2 = -1;
    CHECK(plan_tree_replan(&tree, ship, "ship-via-ci", PLAN_NODE_TASK,
                           PLAN_ORDER_SEQUENCE, 10, &ship2)
          == PLAN_TREE_OK);
    CHECK(plan_tree_node(&tree, ship)->status == PLAN_NODE_SUPERSEDED);
    CHECK(plan_tree_node(&tree, root)->status == PLAN_NODE_PENDING);
    CHECK(plan_tree_is_ready(&tree, ship2) == 1);
    CHECK(plan_tree_stats(&tree, &stats) == PLAN_TREE_OK);
    CHECK(stats.superseded == 1 && stats.failed == 0);
    CHECK(stats.progress_permille == 800); /* 40/50 live cost */
    CHECK(plan_tree_mark_result(&tree, ship2, 1) == PLAN_TREE_OK);
    CHECK(plan_tree_node(&tree, root)->status == PLAN_NODE_DONE);
    CHECK(plan_tree_stats(&tree, &stats) == PLAN_TREE_OK);
    CHECK(stats.progress_permille == 1000 && stats.remaining_cost == 0);
    CHECK(plan_tree_next(&tree, &id) == PLAN_TREE_ERR_STATE);

    /* Depth bound: chain of goals to the limit, then reject. */
    static PlanTree deep;
    plan_tree_init(&deep, 0);
    int parent = -1;
    CHECK(plan_tree_create_root(&deep, "d0", PLAN_ORDER_SEQUENCE,
                                &parent) == PLAN_TREE_OK);
    for (int d = 1; d <= PLAN_TREE_MAX_DEPTH; d++) {
        char name[16];
        snprintf(name, sizeof(name), "d%d", d);
        int child = -1;
        CHECK(plan_tree_add_child(&deep, parent, name, PLAN_NODE_GOAL,
                                  PLAN_ORDER_SEQUENCE, 0, &child)
              == PLAN_TREE_OK);
        parent = child;
    }
    CHECK(plan_tree_add_child(&deep, parent, "too-deep", PLAN_NODE_TASK,
                              PLAN_ORDER_SEQUENCE, 1, &id)
          == PLAN_TREE_ERR_DEPTH);

    /* Replan budget is fixed at init and exhausts fail-closed. */
    static PlanTree tight;
    plan_tree_init(&tight, 1);
    int troot = -1, t1 = -1, t2 = -1;
    CHECK(plan_tree_create_root(&tight, "goal", PLAN_ORDER_SEQUENCE,
                                &troot) == PLAN_TREE_OK);
    CHECK(plan_tree_add_child(&tight, troot, "try1", PLAN_NODE_TASK,
                              PLAN_ORDER_SEQUENCE, 1, &t1)
          == PLAN_TREE_OK);
    CHECK(plan_tree_mark_result(&tight, t1, 0) == PLAN_TREE_OK);
    CHECK(plan_tree_replan(&tight, t1, "try2", PLAN_NODE_TASK,
                           PLAN_ORDER_SEQUENCE, 1, &t2)
          == PLAN_TREE_OK);
    CHECK(plan_tree_mark_result(&tight, t2, 0) == PLAN_TREE_OK);
    before = plan_tree_digest(&tight);
    CHECK(plan_tree_replan(&tight, t2, "try3", PLAN_NODE_TASK,
                           PLAN_ORDER_SEQUENCE, 1, &id)
          == PLAN_TREE_ERR_BUDGET);
    CHECK(plan_tree_digest(&tight) == before);
    /* Non-failed nodes cannot be replanned. */
    CHECK(plan_tree_replan(&tight, troot, "x", PLAN_NODE_TASK,
                           PLAN_ORDER_SEQUENCE, 1, &id)
          == PLAN_TREE_ERR_BUDGET); /* budget checked after state:
                                        root is FAILED here */
    CHECK(plan_tree_replan(&tree, root, "x", PLAN_NODE_TASK,
                           PLAN_ORDER_SEQUENCE, 1, &id)
          == PLAN_TREE_ERR_STATE); /* root DONE, budget remains */

    /* Deterministic digest for identical construction. */
    static PlanTree again;
    plan_tree_init(&again, 1);
    int aroot = -1, a1 = -1, a2 = -1;
    plan_tree_create_root(&again, "goal", PLAN_ORDER_SEQUENCE, &aroot);
    plan_tree_add_child(&again, aroot, "try1", PLAN_NODE_TASK,
                        PLAN_ORDER_SEQUENCE, 1, &a1);
    plan_tree_mark_result(&again, a1, 0);
    plan_tree_replan(&again, a1, "try2", PLAN_NODE_TASK,
                     PLAN_ORDER_SEQUENCE, 1, &a2);
    plan_tree_mark_result(&again, a2, 0);
    CHECK(plan_tree_digest(&again) == plan_tree_digest(&tight));

    if (failures) {
        printf("test_plan_tree: %d failures\n", failures);
        return 1;
    }
    printf("test_plan_tree: OK\n");
    return 0;
}
