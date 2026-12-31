#include "plan_tree.h"

#include <string.h>

static int valid_name(const char *name) {
    return name && name[0] && strlen(name) < PLAN_TREE_NAME_MAX;
}

static int valid_kind_order(PlanNodeKind kind, PlanOrder order,
                            uint32_t cost) {
    if (kind == PLAN_NODE_TASK) return cost > 0;
    if (kind == PLAN_NODE_GOAL)
        return cost == 0 &&
               (order == PLAN_ORDER_SEQUENCE ||
                order == PLAN_ORDER_PARALLEL);
    return 0;
}

static int node_ok(const PlanTree *tree, int id) {
    return tree && id >= 0 && id < tree->node_count;
}

/* Live = not superseded. Done/failed are live history. */
static int is_live(const PlanTree *tree, int id) {
    return tree->nodes[id].status != PLAN_NODE_SUPERSEDED;
}

static int has_live_child(const PlanTree *tree, int id) {
    for (int i = 0; i < tree->node_count; i++)
        if (tree->nodes[i].parent == id && is_live(tree, i)) return 1;
    return 0;
}

void plan_tree_init(PlanTree *tree, uint32_t max_replans) {
    if (!tree) return;
    memset(tree, 0, sizeof(*tree));
    tree->root = -1;
    tree->max_replans = max_replans;
}

static int append_node(PlanTree *tree, int parent, const char *name,
                       PlanNodeKind kind, PlanOrder order, uint32_t cost,
                       int *out_id) {
    if (tree->node_count >= PLAN_TREE_MAX_NODES)
        return PLAN_TREE_ERR_FULL;
    int id = tree->node_count++;
    PlanNode *node = &tree->nodes[id];
    memset(node, 0, sizeof(*node));
    memcpy(node->name, name, strlen(name) + 1);
    node->kind = kind;
    node->order = kind == PLAN_NODE_GOAL ? order : PLAN_ORDER_SEQUENCE;
    node->status = PLAN_NODE_PENDING;
    node->parent = parent;
    node->depth = parent < 0 ? 0 : tree->nodes[parent].depth + 1;
    node->cost = cost;
    if (out_id) *out_id = id;
    return PLAN_TREE_OK;
}

int plan_tree_create_root(PlanTree *tree, const char *name,
                          PlanOrder order, int *out_id) {
    if (!tree || !valid_name(name) ||
        !valid_kind_order(PLAN_NODE_GOAL, order, 0))
        return PLAN_TREE_ERR_INVALID;
    if (tree->root >= 0) return PLAN_TREE_ERR_STATE;
    int rc = append_node(tree, -1, name, PLAN_NODE_GOAL, order, 0, out_id);
    if (rc == PLAN_TREE_OK) tree->root = tree->node_count - 1;
    return rc;
}

int plan_tree_add_child(PlanTree *tree, int parent_id, const char *name,
                        PlanNodeKind kind, PlanOrder order,
                        uint32_t cost, int *out_id) {
    if (!tree || !valid_name(name) ||
        !valid_kind_order(kind, order, cost))
        return PLAN_TREE_ERR_INVALID;
    if (!node_ok(tree, parent_id)) return PLAN_TREE_ERR_NOT_FOUND;
    const PlanNode *parent = &tree->nodes[parent_id];
    if (parent->kind != PLAN_NODE_GOAL) return PLAN_TREE_ERR_STATE;
    for (int cur = parent_id; cur >= 0;
         cur = tree->nodes[cur].parent)
        if (tree->nodes[cur].status != PLAN_NODE_PENDING)
            return PLAN_TREE_ERR_STATE;
    if (parent->depth + 1 > PLAN_TREE_MAX_DEPTH)
        return PLAN_TREE_ERR_DEPTH;
    for (int i = 0; i < tree->node_count; i++) {
        if (tree->nodes[i].parent == parent_id && is_live(tree, i) &&
            strcmp(tree->nodes[i].name, name) == 0)
            return PLAN_TREE_ERR_DUPLICATE;
    }
    return append_node(tree, parent_id, name, kind, order, cost, out_id);
}

const PlanNode *plan_tree_node(const PlanTree *tree, int id) {
    if (!node_ok(tree, id)) return NULL;
    return &tree->nodes[id];
}

/* A subtree is satisfied only when DONE; pending/failed block. */
static int earlier_siblings_done(const PlanTree *tree, int id) {
    int parent = tree->nodes[id].parent;
    if (parent < 0) return 1;
    if (tree->nodes[parent].order == PLAN_ORDER_PARALLEL) return 1;
    for (int i = 0; i < id; i++) {
        if (tree->nodes[i].parent == parent && is_live(tree, i) &&
            tree->nodes[i].status != PLAN_NODE_DONE)
            return 0;
    }
    return 1;
}

int plan_tree_is_ready(const PlanTree *tree, int id) {
    if (!tree) return PLAN_TREE_ERR_INVALID;
    if (!node_ok(tree, id)) return PLAN_TREE_ERR_NOT_FOUND;
    const PlanNode *node = &tree->nodes[id];
    if (node->kind != PLAN_NODE_TASK ||
        node->status != PLAN_NODE_PENDING)
        return 0;
    /* Every ancestor must be live and pending, and sequence order
     * must permit this branch at every level. */
    for (int cur = id; cur >= 0; cur = tree->nodes[cur].parent) {
        if (!is_live(tree, cur) ||
            tree->nodes[cur].status != PLAN_NODE_PENDING)
            return 0;
        if (!earlier_siblings_done(tree, cur)) return 0;
    }
    return 1;
}

int plan_tree_next(const PlanTree *tree, int *out_id) {
    if (!tree || !out_id) return PLAN_TREE_ERR_INVALID;
    for (int i = 0; i < tree->node_count; i++) {
        if (plan_tree_is_ready(tree, i) == 1) {
            *out_id = i;
            return PLAN_TREE_OK;
        }
    }
    return PLAN_TREE_ERR_STATE;
}

int plan_tree_ready_set(const PlanTree *tree, int *out_ids, int cap) {
    if (!tree || cap < 0 || (cap > 0 && !out_ids))
        return PLAN_TREE_ERR_INVALID;
    int written = 0;
    for (int i = 0; i < tree->node_count && written < cap; i++) {
        if (plan_tree_is_ready(tree, i) == 1) out_ids[written++] = i;
    }
    return written;
}

/* Roll completion/failure up from a changed node. */
static void rollup(PlanTree *tree, int id) {
    for (int cur = tree->nodes[id].parent; cur >= 0;
         cur = tree->nodes[cur].parent) {
        if (!is_live(tree, cur)) break;
        int any_failed = 0, all_done = 1, any_live = 0;
        for (int i = 0; i < tree->node_count; i++) {
            if (tree->nodes[i].parent != cur || !is_live(tree, i))
                continue;
            any_live = 1;
            if (tree->nodes[i].status == PLAN_NODE_FAILED)
                any_failed = 1;
            if (tree->nodes[i].status != PLAN_NODE_DONE) all_done = 0;
        }
        if (any_failed) tree->nodes[cur].status = PLAN_NODE_FAILED;
        else if (any_live && all_done)
            tree->nodes[cur].status = PLAN_NODE_DONE;
        else if (tree->nodes[cur].status != PLAN_NODE_DONE)
            tree->nodes[cur].status = PLAN_NODE_PENDING;
    }
}

int plan_tree_mark_result(PlanTree *tree, int id, int succeeded) {
    if (!tree) return PLAN_TREE_ERR_INVALID;
    if (!node_ok(tree, id)) return PLAN_TREE_ERR_NOT_FOUND;
    if (plan_tree_is_ready(tree, id) != 1) return PLAN_TREE_ERR_STATE;
    tree->nodes[id].attempts++;
    tree->nodes[id].status =
        succeeded ? PLAN_NODE_DONE : PLAN_NODE_FAILED;
    tree->outcomes_recorded++;
    rollup(tree, id);
    return PLAN_TREE_OK;
}

static void supersede_subtree(PlanTree *tree, int id) {
    tree->nodes[id].status = PLAN_NODE_SUPERSEDED;
    for (int i = 0; i < tree->node_count; i++)
        if (tree->nodes[i].parent == id &&
            tree->nodes[i].status != PLAN_NODE_SUPERSEDED)
            supersede_subtree(tree, i);
}

int plan_tree_replan(PlanTree *tree, int failed_id, const char *alt_name,
                     PlanNodeKind alt_kind, PlanOrder alt_order,
                     uint32_t alt_cost, int *out_id) {
    if (!tree || !valid_name(alt_name) ||
        !valid_kind_order(alt_kind, alt_order, alt_cost))
        return PLAN_TREE_ERR_INVALID;
    if (!node_ok(tree, failed_id)) return PLAN_TREE_ERR_NOT_FOUND;
    if (tree->nodes[failed_id].status != PLAN_NODE_FAILED)
        return PLAN_TREE_ERR_STATE;
    if (tree->replans_used >= tree->max_replans)
        return PLAN_TREE_ERR_BUDGET;
    if (tree->node_count >= PLAN_TREE_MAX_NODES)
        return PLAN_TREE_ERR_FULL;
    int parent = tree->nodes[failed_id].parent;
    /* Alternative must not collide with a live sibling name
     * (the failed subtree is about to be superseded, so its own
     * name may be reused). */
    if (parent >= 0) {
        for (int i = 0; i < tree->node_count; i++) {
            if (i != failed_id && tree->nodes[i].parent == parent &&
                is_live(tree, i) &&
                strcmp(tree->nodes[i].name, alt_name) == 0)
                return PLAN_TREE_ERR_DUPLICATE;
        }
        if (tree->nodes[parent].depth + 1 > PLAN_TREE_MAX_DEPTH)
            return PLAN_TREE_ERR_DEPTH;
    }
    supersede_subtree(tree, failed_id);
    tree->replans_used++;
    /* Revive failed ancestors: their failure came from this
     * subtree, which is now superseded. Rollup recomputes. */
    for (int cur = parent; cur >= 0; cur = tree->nodes[cur].parent)
        if (tree->nodes[cur].status == PLAN_NODE_FAILED)
            tree->nodes[cur].status = PLAN_NODE_PENDING;
    int new_id = -1;
    int rc = append_node(tree, parent, alt_name, alt_kind, alt_order,
                         alt_cost, &new_id);
    if (rc != PLAN_TREE_OK) return rc; /* unreachable: checked above */
    if (parent < 0) tree->root = new_id;
    else rollup(tree, new_id);
    if (out_id) *out_id = new_id;
    return PLAN_TREE_OK;
}

static uint32_t critical_path(const PlanTree *tree, int id) {
    const PlanNode *node = &tree->nodes[id];
    if (node->status == PLAN_NODE_DONE ||
        node->status == PLAN_NODE_SUPERSEDED)
        return 0;
    if (node->kind == PLAN_NODE_TASK) return node->cost;
    uint32_t sum = 0, max = 0;
    for (int i = 0; i < tree->node_count; i++) {
        if (tree->nodes[i].parent != id || !is_live(tree, i)) continue;
        uint32_t child = critical_path(tree, i);
        sum += child;
        if (child > max) max = child;
    }
    return node->order == PLAN_ORDER_PARALLEL ? max : sum;
}

int plan_tree_stats(const PlanTree *tree, PlanTreeStats *out) {
    if (!tree || !out) return PLAN_TREE_ERR_INVALID;
    memset(out, 0, sizeof(*out));
    uint64_t live_task_cost = 0, done_task_cost = 0;
    for (int i = 0; i < tree->node_count; i++) {
        const PlanNode *node = &tree->nodes[i];
        out->nodes++;
        if (node->depth > out->max_depth) out->max_depth = node->depth;
        switch (node->status) {
        case PLAN_NODE_PENDING: out->pending++; break;
        case PLAN_NODE_DONE: out->done++; break;
        case PLAN_NODE_FAILED: out->failed++; break;
        case PLAN_NODE_SUPERSEDED: out->superseded++; break;
        }
        if (node->kind == PLAN_NODE_GOAL) out->goals++;
        else out->tasks++;
        if (!is_live(tree, i)) continue;
        if (node->kind == PLAN_NODE_GOAL &&
            node->status == PLAN_NODE_PENDING &&
            !has_live_child(tree, i))
            out->unexpanded++;
        if (node->kind == PLAN_NODE_TASK) {
            live_task_cost += node->cost;
            if (node->status == PLAN_NODE_DONE)
                done_task_cost += node->cost;
            else
                out->remaining_cost += node->cost;
        }
        if (plan_tree_is_ready(tree, i) == 1) out->ready++;
    }
    if (tree->root >= 0)
        out->critical_path_cost = critical_path(tree, tree->root);
    out->progress_permille = live_task_cost
        ? (int)(done_task_cost * 1000 / live_task_cost) : 0;
    return PLAN_TREE_OK;
}

uint64_t plan_tree_digest(const PlanTree *tree) {
    if (!tree) return 0;
    uint64_t hash = 1469598103934665603ULL; /* FNV-1a offset */
    for (int i = 0; i < tree->node_count; i++) {
        const PlanNode *node = &tree->nodes[i];
        const unsigned char *p = (const unsigned char *)node->name;
        while (*p) { hash ^= *p++; hash *= 1099511628211ULL; }
        uint64_t fields = (uint64_t)(node->kind) |
                          ((uint64_t)(node->order) << 8) |
                          ((uint64_t)(node->status) << 16) |
                          ((uint64_t)(uint32_t)(node->parent + 1) << 24) |
                          ((uint64_t)node->cost << 40);
        for (int b = 0; b < 8; b++) {
            hash ^= (fields >> (b * 8)) & 0xff;
            hash *= 1099511628211ULL;
        }
    }
    hash ^= (uint64_t)tree->replans_used + 0x9e3779b97f4a7c15ULL;
    hash *= 1099511628211ULL;
    return hash;
}
