#include "self_improvement_proposal.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>

int main(void) {
    SelfImprovementProposalState state;
    self_improvement_proposal_init(&state);

    int root = self_improvement_proposal_add(&state, "reasoning", "optimize",
        "reduce redundant inference work", 0.4f, 0.2f);
    assert(root == 1);
    assert(self_improvement_proposal_get(&state, root)->depth == 0);

    /* Recursively decompose a broad improvement into bounded subproblems. */
    int child = self_improvement_proposal_add_child(&state, root, "reasoning",
        "cache", "measure repeated inference", 0.2f, 0.1f);
    int grandchild = self_improvement_proposal_add_child(&state, child, "memory",
        "index", "measure lookup cost", 0.1f, 0.1f);
    assert(child == 2 && grandchild == 3);
    assert(self_improvement_proposal_get(&state, grandchild)->depth == 2);
    assert(self_improvement_proposal_descendant_count(&state, root) == 2);
    assert(self_improvement_proposal_descendant_count(&state, child) == 1);
    assert(self_improvement_proposal_descendant_count(&state, 999) == -1);

    /* Enforce lifecycle: test -> measured validation -> explicit review. */
    assert(self_improvement_proposal_begin(&state, root) == 0);
    assert(self_improvement_proposal_request_promotion(&state, root) == -1);
    assert(self_improvement_proposal_record_result(&state, root, 0.5f, 0.7f, 0.05f) == 1);
    assert(self_improvement_proposal_get(&state, root)->status == SELF_IMPROVEMENT_VALIDATED);
    assert(self_improvement_proposal_record_result(&state, root, 0.5f, 0.9f, 0.0f) == -1);
    assert(self_improvement_proposal_request_promotion(&state, root) == 0);
    assert(self_improvement_proposal_approve(&state, root, 0) == -1);
    assert(self_improvement_proposal_get(&state, root)->status == SELF_IMPROVEMENT_PROMOTION_PENDING);
    assert(self_improvement_proposal_approve(&state, root, 1) == 0);
    assert(self_improvement_proposal_approve(&state, root, 1) == -1);

    /* A failed experiment is retained as a rejection, never promoted. */
    assert(self_improvement_proposal_begin(&state, child) == 0);
    assert(self_improvement_proposal_record_result(&state, child, 0.8f, 0.7f, 0.01f) == 0);
    assert(self_improvement_proposal_request_promotion(&state, child) == -1);
    assert(self_improvement_proposal_approve(&state, child, 1) == -1);

    /* Invalid metrics and unsafe proposal bounds are rejected. */
    assert(self_improvement_proposal_add(&state, "x", "y", "z", NAN, 0.1f) == -1);
    assert(self_improvement_proposal_add(&state, "x", "y", "z", 0.1f, 1.1f) == -1);
    assert(self_improvement_proposal_add_child(&state, 999, "x", "y", "z", 0.1f, 0.1f) == -1);
    assert(self_improvement_proposal_add_child(&state, root, "x", "y", "z", 0.1f, 0.1f) == -1);

    /* Hard recursion bound; rejected parents cannot grow new branches. */
    int depth_root = self_improvement_proposal_add(&state, "bounded", "decompose",
        "independent recursion-depth fixture", 0.1f, 0.1f);
    assert(depth_root > 0);
    int cursor = depth_root;
    for (unsigned int i = 1; i <= SELF_IMPROVEMENT_MAX_DEPTH; i++) {
        cursor = self_improvement_proposal_add_child(&state, cursor, "bounded",
            "decompose", "bounded recursive subproblem", 0.1f, 0.1f);
        assert(cursor > 0);
    }
    assert(self_improvement_proposal_add_child(&state, cursor, "bounded",
        "too-deep", "must stop at depth limit", 0.1f, 0.1f) == -1);
    assert(self_improvement_proposal_set_status(&state, grandchild, SELF_IMPROVEMENT_ACCEPTED) == -1);
    assert(self_improvement_proposal_set_status(&state, grandchild, SELF_IMPROVEMENT_REJECTED) == 0);
    assert(self_improvement_proposal_add_child(&state, grandchild, "x", "y", "rejected parent", 0.1f, 0.1f) == -1);

    puts("test_recursive_self_improvement: OK");
    return 0;
}
