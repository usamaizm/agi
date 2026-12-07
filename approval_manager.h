#ifndef APPROVAL_MANAGER_H
#define APPROVAL_MANAGER_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#define APPROVAL_MAX_REQUESTS 48
#define APPROVAL_MAX_VOTES 8
#define APPROVAL_TEXT 96
typedef enum { APPROVAL_PENDING=0, APPROVAL_GRANTED, APPROVAL_DENIED, APPROVAL_EXPIRED } ApprovalStatus;
/* Approval votes are recorded by distinct approver identities. */
typedef struct { char approver[APPROVAL_TEXT]; bool approved; } ApprovalVote;
typedef struct { uint32_t id; char requester[APPROVAL_TEXT],action[APPROVAL_TEXT],resource[APPROVAL_TEXT]; unsigned required,approval_count; uint64_t expires_at; ApprovalStatus status; ApprovalVote votes[APPROVAL_MAX_VOTES]; size_t vote_count; } ApprovalRequest;
typedef struct { ApprovalRequest requests[APPROVAL_MAX_REQUESTS]; size_t count; uint64_t rejected; } ApprovalManager;
void approval_manager_init(ApprovalManager *manager);
uint32_t approval_request(ApprovalManager *manager,const char *requester,const char *action,const char *resource,unsigned required,uint64_t expires_at);
bool approval_cast(ApprovalManager *manager,uint32_t request_id,const char *approver,bool approve,uint64_t now);
const ApprovalRequest *approval_get(ApprovalManager *manager,uint32_t request_id,uint64_t now);
#endif
