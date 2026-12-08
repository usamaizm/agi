#include "branch.h"
#include "context.h"

void branch_init(void* state) {
    BranchState* bs = (BranchState*)state;
    bs->taken_count = 0;
    bs->not_taken_count = 0;
    bs->prediction_accuracy = 0.0f;
    bs->last_hint = 0;
}

void branch_run(void* state) {
    BranchState* bs = (BranchState*)state;
    if (!bs) return;
    if (bs->prediction_accuracy > 0.5f) {
        context_add_reward(0.1f, 0);
    }
}

void branch_cleanup(void* state) {
    (void)state;
}

void branch_taken(BranchState* bs) {
    if (!bs) return;
    bs->taken_count++;
    bs->last_hint = 1;
    int total = bs->taken_count + bs->not_taken_count;
    bs->prediction_accuracy = total > 0 ? (float)bs->taken_count / total : 0.0f;
}

void branch_not_taken(BranchState* bs) {
    if (!bs) return;
    bs->not_taken_count++;
    bs->last_hint = 0;
    int total = bs->taken_count + bs->not_taken_count;
    bs->prediction_accuracy = total > 0 ? (float)bs->not_taken_count / total : 0.0f;
}

float branch_accuracy(BranchState* bs) {
    return bs ? bs->prediction_accuracy : 0.0f;
}

static BranchState branch_state = {0};

BranchState* branch_module_state(void) {
    return &branch_state;
}

Module* branch_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "branch", &branch_state, branch_init, branch_run, branch_cleanup);
    }
    return &m;
}
