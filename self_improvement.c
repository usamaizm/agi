#include "self_improvement_proposal.h"
#include "module.h"
#include "context.h"
#include <string.h>
#include <stdio.h>
#include <time.h>

static SelfImprovementProposalState state = {0};

void self_improvement_proposal_init(void* state_ptr) {
    SelfImprovementProposalState* sp = (SelfImprovementProposalState*)state_ptr;
    if (!sp) return;
    memset(sp, 0, sizeof(SelfImprovementProposalState));
    sp->next_id = 1;
    printf("[SelfImprovementProposal] Module initialized\n");
}

void self_improvement_proposal_run(void* state_ptr) {
    SelfImprovementProposalState* sp = (SelfImprovementProposalState*)state_ptr;
    SystemContext* ctx = agi_context();
    if (!sp || !ctx) return;

    for (int i = 0; i < sp->proposal_count; i++) {
        SelfImprovementProposal* p = &sp->proposals[i];
        if (p->status == SELF_IMPROVEMENT_PENDING) {
            emit_action(ctx, ACTION_REWARD, p->expected_gain * 0.02f, 0);
        } else if (p->status == SELF_IMPROVEMENT_ACCEPTED) {
            emit_action(ctx, ACTION_REWARD, 0.1f, 0);
        } else if (p->status == SELF_IMPROVEMENT_REJECTED) {
            emit_action(ctx, ACTION_PENALTY, 0.02f, 0);
        }
    }

    if (sp->proposal_count > 0) {
        const SelfImprovementProposal* latest = self_improvement_proposal_latest(sp);
        if (latest && latest->status == SELF_IMPROVEMENT_TESTING) {
            emit_action(ctx, ACTION_REWARD, 0.05f, 0);
        }
    }
}

void self_improvement_proposal_cleanup(void* state_ptr) {
    (void)state_ptr;
}

int self_improvement_proposal_add(SelfImprovementProposalState* sp, const char* target_module, const char* change_type, const char* rationale, float expected_gain, float risk) {
    if (!sp || !target_module || !change_type || !rationale) return -1;
    if (sp->proposal_count >= SELF_IMPROVEMENT_MAX_PROPOSALS) return -1;
    SelfImprovementProposal* p = &sp->proposals[sp->proposal_count++];
    p->id = sp->next_id++;
    strncpy(p->target_module, target_module, sizeof(p->target_module) - 1);
    p->target_module[sizeof(p->target_module) - 1] = '\0';
    strncpy(p->change_type, change_type, sizeof(p->change_type) - 1);
    p->change_type[sizeof(p->change_type) - 1] = '\0';
    strncpy(p->rationale, rationale, sizeof(p->rationale) - 1);
    p->rationale[sizeof(p->rationale) - 1] = '\0';
    p->expected_gain = expected_gain;
    p->risk = risk;
    p->status = SELF_IMPROVEMENT_PENDING;
    return p->id;
}

int self_improvement_proposal_set_status(SelfImprovementProposalState* sp, int id, SelfImprovementStatus status) {
    if (!sp || id <= 0) return -1;
    for (int i = 0; i < sp->proposal_count; i++) {
        if (sp->proposals[i].id == id) {
            sp->proposals[i].status = status;
            return 0;
        }
    }
    return -1;
}

const SelfImprovementProposal* self_improvement_proposal_latest(SelfImprovementProposalState* sp) {
    if (!sp || sp->proposal_count == 0) return NULL;
    return &sp->proposals[sp->proposal_count - 1];
}

SelfImprovementProposalState* self_improvement_proposal_module_state(void) {
    return &state;
}

Module* self_improvement_proposal_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "self_improvement_proposal", &state, self_improvement_proposal_init, self_improvement_proposal_run, self_improvement_proposal_cleanup);
    }
    return &m;
}
