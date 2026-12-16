#ifndef SELF_IMPROVEMENT_PROPOSAL_H
#define SELF_IMPROVEMENT_PROPOSAL_H

#include "module.h"

#define SELF_IMPROVEMENT_MAX_PROPOSALS 64
#define SELF_IMPROVEMENT_MAX_DEPTH 8

typedef enum {
    SELF_IMPROVEMENT_PENDING = 0,
    SELF_IMPROVEMENT_TESTING,
    SELF_IMPROVEMENT_VALIDATED,
    SELF_IMPROVEMENT_PROMOTION_PENDING,
    SELF_IMPROVEMENT_ACCEPTED,
    SELF_IMPROVEMENT_REJECTED
} SelfImprovementStatus;

typedef struct {
    int id;
    int parent_id;
    unsigned int depth;
    char target_module[32];
    char change_type[32];
    char rationale[128];
    float expected_gain;
    float risk;
    float baseline_score;
    float candidate_score;
    SelfImprovementStatus status;
    int result_recorded;
} SelfImprovementProposal;

typedef struct {
    SelfImprovementProposal proposals[SELF_IMPROVEMENT_MAX_PROPOSALS];
    int proposal_count;
    int next_id;
} SelfImprovementProposalState;

void self_improvement_proposal_init(void* state);
void self_improvement_proposal_run(void* state);
void self_improvement_proposal_cleanup(void* state);

/* Root proposals start at depth zero. Child proposals recursively decompose
 * an existing proposal, with a hard depth and total-proposal budget. */
int self_improvement_proposal_add(SelfImprovementProposalState* sp, const char* target_module, const char* change_type, const char* rationale, float expected_gain, float risk);
int self_improvement_proposal_add_child(SelfImprovementProposalState* sp, int parent_id, const char* target_module, const char* change_type, const char* rationale, float expected_gain, float risk);
int self_improvement_proposal_begin(SelfImprovementProposalState* sp, int id);
int self_improvement_proposal_record_result(SelfImprovementProposalState* sp, int id, float baseline_score, float candidate_score, float minimum_gain);
int self_improvement_proposal_request_promotion(SelfImprovementProposalState* sp, int id);
/* Approval is an explicit caller action; no evaluation can approve itself. */
/* The integration must authenticate the reviewer before passing approval_granted=1. */
int self_improvement_proposal_approve(SelfImprovementProposalState* sp, int id, int approval_granted);
int self_improvement_proposal_set_status(SelfImprovementProposalState* sp, int id, SelfImprovementStatus status);
const SelfImprovementProposal* self_improvement_proposal_get(const SelfImprovementProposalState* sp, int id);
const SelfImprovementProposal* self_improvement_proposal_latest(SelfImprovementProposalState* sp);
int self_improvement_proposal_descendant_count(const SelfImprovementProposalState* sp, int id);

SelfImprovementProposalState* self_improvement_proposal_module_state(void);
Module* self_improvement_proposal_module(void);

#endif
