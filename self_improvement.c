#include "self_improvement_proposal.h"
#include "module.h"
#include "context.h"
#include <math.h>
#include <string.h>
#include <stdio.h>

static SelfImprovementProposalState state = {0};

static SelfImprovementProposal* find_proposal(SelfImprovementProposalState* sp, int id) {
    if (!sp || id <= 0 || sp->proposal_count < 0 ||
        sp->proposal_count > SELF_IMPROVEMENT_MAX_PROPOSALS) return NULL;
    for (int i = 0; i < sp->proposal_count; i++) {
        if (sp->proposals[i].id == id) return &sp->proposals[i];
    }
    return NULL;
}

static int valid_text(const char* value) {
    return value && value[0] != '\0';
}

static int valid_scores(float expected_gain, float risk) {
    return isfinite(expected_gain) && isfinite(risk) &&
           expected_gain >= 0.0f && expected_gain <= 1.0f &&
           risk >= 0.0f && risk <= 1.0f;
}

static int add_proposal(SelfImprovementProposalState* sp, int parent_id,
                        const char* target_module, const char* change_type,
                        const char* rationale, float expected_gain, float risk) {
    if (!sp || !valid_text(target_module) || !valid_text(change_type) ||
        !valid_text(rationale) || !valid_scores(expected_gain, risk) ||
        sp->proposal_count < 0 || sp->proposal_count >= SELF_IMPROVEMENT_MAX_PROPOSALS ||
        sp->next_id <= 0) return -1;

    SelfImprovementProposal* parent = NULL;
    unsigned int depth = 0;
    if (parent_id != 0) {
        parent = find_proposal(sp, parent_id);
        if (!parent || parent->status == SELF_IMPROVEMENT_REJECTED ||
            parent->status == SELF_IMPROVEMENT_ACCEPTED ||
            parent->depth >= SELF_IMPROVEMENT_MAX_DEPTH) return -1;
        depth = parent->depth + 1;
    }

    SelfImprovementProposal* p = &sp->proposals[sp->proposal_count];
    memset(p, 0, sizeof(*p));
    p->id = sp->next_id++;
    p->parent_id = parent_id;
    p->depth = depth;
    strncpy(p->target_module, target_module, sizeof(p->target_module) - 1);
    strncpy(p->change_type, change_type, sizeof(p->change_type) - 1);
    strncpy(p->rationale, rationale, sizeof(p->rationale) - 1);
    p->expected_gain = expected_gain;
    p->risk = risk;
    p->status = SELF_IMPROVEMENT_PENDING;
    sp->proposal_count++;
    return p->id;
}

void self_improvement_proposal_init(void* state_ptr) {
    SelfImprovementProposalState* sp = (SelfImprovementProposalState*)state_ptr;
    if (!sp) return;
    memset(sp, 0, sizeof(SelfImprovementProposalState));
    sp->next_id = 1;
    printf("[SelfImprovementProposal] Module initialized\n");
}

void self_improvement_proposal_run(void* state_ptr) {
    /* Deliberately observational only: proposals do not mint reward, execute
       candidate code, or change trusted runtime state from the module loop. */
    (void)state_ptr;
}

void self_improvement_proposal_cleanup(void* state_ptr) {
    (void)state_ptr;
}

int self_improvement_proposal_add(SelfImprovementProposalState* sp,
                                  const char* target_module, const char* change_type,
                                  const char* rationale, float expected_gain, float risk) {
    return add_proposal(sp, 0, target_module, change_type, rationale, expected_gain, risk);
}

int self_improvement_proposal_add_child(SelfImprovementProposalState* sp, int parent_id,
                                        const char* target_module, const char* change_type,
                                        const char* rationale, float expected_gain, float risk) {
    if (parent_id <= 0) return -1;
    return add_proposal(sp, parent_id, target_module, change_type, rationale, expected_gain, risk);
}

const SelfImprovementProposal* self_improvement_proposal_get(const SelfImprovementProposalState* sp, int id) {
    if (!sp || id <= 0 || sp->proposal_count < 0 ||
        sp->proposal_count > SELF_IMPROVEMENT_MAX_PROPOSALS) return NULL;
    for (int i = 0; i < sp->proposal_count; i++) {
        if (sp->proposals[i].id == id) return &sp->proposals[i];
    }
    return NULL;
}

int self_improvement_proposal_begin(SelfImprovementProposalState* sp, int id) {
    SelfImprovementProposal* p = find_proposal(sp, id);
    if (!p || p->status != SELF_IMPROVEMENT_PENDING) return -1;
    p->status = SELF_IMPROVEMENT_TESTING;
    return 0;
}

int self_improvement_proposal_record_result(SelfImprovementProposalState* sp, int id,
                                             float baseline_score, float candidate_score,
                                             float minimum_gain) {
    SelfImprovementProposal* p = find_proposal(sp, id);
    if (!p || p->status != SELF_IMPROVEMENT_TESTING || p->result_recorded ||
        !isfinite(baseline_score) || !isfinite(candidate_score) ||
        !isfinite(minimum_gain) || minimum_gain < 0.0f) return -1;
    p->baseline_score = baseline_score;
    p->candidate_score = candidate_score;
    p->result_recorded = 1;
    p->status = candidate_score >= baseline_score + minimum_gain
        ? SELF_IMPROVEMENT_VALIDATED : SELF_IMPROVEMENT_REJECTED;
    return p->status == SELF_IMPROVEMENT_VALIDATED ? 1 : 0;
}

int self_improvement_proposal_request_promotion(SelfImprovementProposalState* sp, int id) {
    SelfImprovementProposal* p = find_proposal(sp, id);
    if (!p || p->status != SELF_IMPROVEMENT_VALIDATED || !p->result_recorded) return -1;
    p->status = SELF_IMPROVEMENT_PROMOTION_PENDING;
    return 0;
}

int self_improvement_proposal_approve(SelfImprovementProposalState* sp, int id, int approval_granted) {
    SelfImprovementProposal* p = find_proposal(sp, id);
    if (!p || p->status != SELF_IMPROVEMENT_PROMOTION_PENDING || approval_granted != 1) return -1;
    p->status = SELF_IMPROVEMENT_ACCEPTED;
    return 0;
}

int self_improvement_proposal_set_status(SelfImprovementProposalState* sp, int id,
                                          SelfImprovementStatus status) {
    SelfImprovementProposal* p = find_proposal(sp, id);
    if (!p) return -1;
    if (status == SELF_IMPROVEMENT_TESTING && p->status == SELF_IMPROVEMENT_PENDING)
        return self_improvement_proposal_begin(sp, id);
    if (status == SELF_IMPROVEMENT_REJECTED &&
        p->status != SELF_IMPROVEMENT_ACCEPTED &&
        p->status != SELF_IMPROVEMENT_REJECTED) {
        p->status = SELF_IMPROVEMENT_REJECTED;
        return 0;
    }
    /* VALIDATED, PROMOTION_PENDING, and ACCEPTED have dedicated gated APIs. */
    return -1;
}

const SelfImprovementProposal* self_improvement_proposal_latest(SelfImprovementProposalState* sp) {
    if (!sp || sp->proposal_count <= 0 || sp->proposal_count > SELF_IMPROVEMENT_MAX_PROPOSALS) return NULL;
    return &sp->proposals[sp->proposal_count - 1];
}

static int count_children_recursive(const SelfImprovementProposalState* sp, int parent_id,
                                    unsigned int depth) {
    if (!sp || depth > SELF_IMPROVEMENT_MAX_DEPTH) return 0;
    int total = 0;
    for (int i = 0; i < sp->proposal_count; i++) {
        if (sp->proposals[i].parent_id == parent_id) {
            total++;
            total += count_children_recursive(sp, sp->proposals[i].id, depth + 1);
        }
    }
    return total;
}

int self_improvement_proposal_descendant_count(const SelfImprovementProposalState* sp, int id) {
    if (!self_improvement_proposal_get(sp, id)) return -1;
    return count_children_recursive(sp, id, 0);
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
