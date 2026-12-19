#include "branch.h"
#include <limits.h>
#include <string.h>

static BranchState branch_state = {0};

static void branch_derive(BranchState* bs) {
    double total = (double)bs->taken_count +
                   (double)bs->not_taken_count;
    bs->prediction_accuracy = total > 0.0
        ? (float)((double)bs->taken_count / total)
        : -1.0f;
}

static int branch_report_valid(const BranchReportMsg* m) {
    if (m->taken_count < 0 || m->not_taken_count < 0 ||
        m->last_hint < -1 || m->last_hint > 1) {
        return 0;
    }
    if (m->taken_count == 0 && m->not_taken_count == 0) {
        return m->last_hint == -1;
    }
    if (m->last_hint == 1) return m->taken_count > 0;
    if (m->last_hint == 0) return m->not_taken_count > 0;
    return 0;
}

void branch_init(void* state) {
    if (!state) return;
    memset(state, 0, sizeof(BranchState));
    BranchState* bs = (BranchState*)state;
    bs->prediction_accuracy = -1.0f;
    bs->last_hint = -1;
}

void branch_run(void* state) {
    /* Ticking predicts and takes nothing. */
    (void)state;
}

void branch_cleanup(void* state) {
    branch_init(state);
}

void branch_taken(BranchState* bs) {
    if (!bs || bs->taken_count < 0 ||
        bs->not_taken_count < 0 ||
        bs->taken_count >= INT_MAX) {
        return;
    }
    bs->taken_count++;
    bs->last_hint = 1;
    branch_derive(bs);
}

void branch_not_taken(BranchState* bs) {
    if (!bs || bs->taken_count < 0 ||
        bs->not_taken_count < 0 ||
        bs->not_taken_count >= INT_MAX) {
        return;
    }
    bs->not_taken_count++;
    bs->last_hint = 0;
    branch_derive(bs);
}

float branch_accuracy(BranchState* bs) {
    if (!bs || bs->taken_count < 0 ||
        bs->not_taken_count < 0) {
        return -1.0f;
    }
    double total = (double)bs->taken_count +
                   (double)bs->not_taken_count;
    return total > 0.0
        ? (float)((double)bs->taken_count / total)
        : -1.0f;
}

int branch_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(BranchReportMsg)) {
        return -1;
    }
    BranchReportMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    if (!branch_report_valid(&payload)) return -1;
    memset(&branch_state, 0, sizeof(branch_state));
    branch_state.taken_count = payload.taken_count;
    branch_state.not_taken_count = payload.not_taken_count;
    branch_state.last_hint = payload.last_hint;
    branch_derive(&branch_state);
    return 0;
}

BranchState* branch_module_state(void) {
    return &branch_state;
}

Module* branch_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "branch", &branch_state,
                      branch_init, branch_run, branch_cleanup);
    }
    return &m;
}
