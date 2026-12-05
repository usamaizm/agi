#ifndef SELF_IMPROVEMENT_PROPOSAL_H
#define SELF_IMPROVEMENT_PROPOSAL_H

#include "module.h"

#define SELF_IMPROVEMENT_MAX_PROPOSALS 64

typedef enum {
    SELF_IMPROVEMENT_PENDING = 0,
    SELF_IMPROVEMENT_TESTING,
    SELF_IMPROVEMENT_ACCEPTED,
    SELF_IMPROVEMENT_REJECTED
} SelfImprovementStatus;

typedef struct {
    int id;
    char target_module[32];
    char change_type[32];
    char rationale[128];
    float expected_gain;
    float risk;
    SelfImprovementStatus status;
} SelfImprovementProposal;

typedef struct {
    SelfImprovementProposal proposals[SELF_IMPROVEMENT_MAX_PROPOSALS];
    int proposal_count;
    int next_id;
} SelfImprovementProposalState;

void self_improvement_proposal_init(void* state);
void self_improvement_proposal_run(void* state);
void self_improvement_proposal_cleanup(void* state);

int self_improvement_proposal_add(SelfImprovementProposalState* sp, const char* target_module, const char* change_type, const char* rationale, float expected_gain, float risk);
int self_improvement_proposal_set_status(SelfImprovementProposalState* sp, int id, SelfImprovementStatus status);
const SelfImprovementProposal* self_improvement_proposal_latest(SelfImprovementProposalState* sp);

SelfImprovementProposalState* self_improvement_proposal_module_state(void);
Module* self_improvement_proposal_module(void);

#endif
