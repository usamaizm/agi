#ifndef SELF_IMPROVEMENT_PROPOSAL_H
#define SELF_IMPROVEMENT_PROPOSAL_H

#include "module.h"
#include "port.h"
#include <stdint.h>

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

/* Binary MSG_NOTIFY payload: appends the producer-reported
 * proposal exactly (text zero-padded and message-bounded;
 * longer rationale via the explicit add APIs) with
 * proposal_count/next_id assertions. An empty target is a
 * totals-only assertion matching current counts exactly.
 * A report must be PENDING with no result recorded and
 * scores unreported (-1): testing, validation, promotion,
 * and approval are explicit gated actions only, and a
 * report claiming any later status rejects untouched.
 * Nothing is tested, promoted, or approved by message. */
typedef struct {
    char target_module[32];
    char change_type[32];
    char rationale[64];
    float expected_gain;
    float risk;
    float baseline_score;
    float candidate_score;
    int32_t parent_id;
    int32_t status;
    int32_t result_recorded;
    int32_t proposal_count;
    int32_t next_id;
} SelfImprovementProposalReportMsg;

/* Real handler (dummy-handler tranche 41): MSG_NOTIFY
 * SelfImprovementProposalReportMsg appends the
 * producer-reported pending proposal. Unknown types and
 * malformed payloads reject (-1) with state untouched. */

#define SELF_IMPROVEMENT_CMD_MAGIC 0x53493131u
typedef enum { SELF_IMPROVEMENT_CMD_ADD=1, SELF_IMPROVEMENT_CMD_BEGIN=2, SELF_IMPROVEMENT_CMD_RECORD_RESULT=3, SELF_IMPROVEMENT_CMD_QUERY=4 } SelfImprovementCmdOp;
typedef struct { uint32_t magic; int32_t op; int32_t id; char target_module[32]; char change_type[32]; char rationale[64]; float expected_gain; float risk; float baseline_score; float candidate_score; float minimum_gain; } SelfImprovementCmdMsg;
/* Tranche 7: MSG_REQUEST add/begin/record-result/query. No promotion/approval by message. */
int self_improvement_proposal_handle_message(const Message* msg);

SelfImprovementProposalState* self_improvement_proposal_module_state(void);
Module* self_improvement_proposal_module(void);

#endif
