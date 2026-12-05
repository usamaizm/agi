#ifndef CONTRACT_H
#define CONTRACT_H

#include "module.h"

#define CONTRACT_NAME_MAX 64
#define CONTRACT_TEXT_MAX 160

typedef struct {
    char name[CONTRACT_NAME_MAX];
    char input[CONTRACT_TEXT_MAX];
    char output[CONTRACT_TEXT_MAX];
    char failure_mode[CONTRACT_TEXT_MAX];
    int enforced;
} ContractDescriptor;

typedef struct {
    ContractDescriptor current;
    int initialized;
} ContractState;

void contract_init(void* state);
void contract_run(void* state);
void contract_cleanup(void* state);

void contract_define(ContractState* cs, const char* name, const char* input, const char* output, const char* failure_mode);
void contract_set_enforced(ContractState* cs, int enforced);
const ContractDescriptor* contract_descriptor(ContractState* cs);

ContractState* contract_module_state(void);
Module* contract_module(void);

#endif
