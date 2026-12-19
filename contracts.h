#ifndef CONTRACTS_H
#define CONTRACTS_H

#include "contract.h"

#define CONTRACTS_MAX 256

typedef struct {
    ContractDescriptor entries[CONTRACTS_MAX];
    int contract_count;
    int enforced_count;
} ContractsState;

void contracts_init(void* state);
void contracts_run(void* state);
void contracts_cleanup(void* state);

/* Appends exactly: an invalid descriptor, a duplicate
 * name, and a full table reject (-1) instead of silently
 * replacing an entry; enforced_count is exact on
 * append. */
int contracts_add(ContractsState* cs, const ContractDescriptor* descriptor);
const ContractDescriptor* contracts_find(ContractsState* cs, const char* name);
/* Exactly 0/1 on a recorded contract; an unknown name or
 * a non-0/1 flag rejects (-1), never coerced, and
 * enforced_count stays exact. */
int contracts_set_enforced(ContractsState* cs, const char* name, int enforced);
int contracts_count(ContractsState* cs);

/* Real handler (dummy-handler tranche 23): MSG_NOTIFY
 * ContractReportMsg appends the producer-reported
 * descriptor exactly. Unknown types and malformed
 * payloads reject (-1) with state untouched. */
int contracts_handle_message(const Message* msg);

ContractsState* contracts_module_state(void);
Module* contracts_module(void);

#endif
