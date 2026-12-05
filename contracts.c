#include "contracts.h"
#include <string.h>

static ContractsState state = {0};

void contracts_init(void* state_ptr) {
    ContractsState* cs = (ContractsState*)state_ptr;
    if (!cs) return;
    memset(cs, 0, sizeof(ContractsState));
}

void contracts_run(void* state_ptr) {
    ContractsState* cs = (ContractsState*)state_ptr;
    if (!cs) return;
    cs->enforced_count = 0;
    for (int i = 0; i < cs->contract_count; i++) {
        if (cs->entries[i].enforced) cs->enforced_count++;
    }
}

void contracts_cleanup(void* state_ptr) {
    (void)state_ptr;
}

int contracts_add(ContractsState* cs, const ContractDescriptor* descriptor) {
    if (!cs || !descriptor || cs->contract_count >= CONTRACTS_MAX) return -1;
    for (int i = 0; i < cs->contract_count; i++) {
        if (strcmp(cs->entries[i].name, descriptor->name) == 0) {
            cs->entries[i] = *descriptor;
            return i;
        }
    }
    cs->entries[cs->contract_count] = *descriptor;
    return cs->contract_count++;
}

const ContractDescriptor* contracts_find(ContractsState* cs, const char* name) {
    if (!cs || !name) return NULL;
    for (int i = 0; i < cs->contract_count; i++) {
        if (strcmp(cs->entries[i].name, name) == 0) return &cs->entries[i];
    }
    return NULL;
}

int contracts_set_enforced(ContractsState* cs, const char* name, int enforced) {
    if (!cs || !name) return -1;
    for (int i = 0; i < cs->contract_count; i++) {
        if (strcmp(cs->entries[i].name, name) == 0) {
            cs->entries[i].enforced = enforced ? 1 : 0;
            return 0;
        }
    }
    return -1;
}

int contracts_count(ContractsState* cs) {
    return cs ? cs->contract_count : 0;
}

ContractsState* contracts_module_state(void) {
    return &state;
}

Module* contracts_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "contracts", &state, contracts_init, contracts_run, contracts_cleanup);
    }
    return &m;
}
