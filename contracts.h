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

int contracts_add(ContractsState* cs, const ContractDescriptor* descriptor);
const ContractDescriptor* contracts_find(ContractsState* cs, const char* name);
int contracts_set_enforced(ContractsState* cs, const char* name, int enforced);
int contracts_count(ContractsState* cs);

ContractsState* contracts_module_state(void);
Module* contracts_module(void);

#endif
