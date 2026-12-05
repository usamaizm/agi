#include "contract.h"
#include <string.h>
#include "context.h"

static ContractState state = {0};

void contract_init(void* state_ptr) {
    ContractState* cs = (ContractState*)state_ptr;
    if (!cs) return;
    memset(cs, 0, sizeof(ContractState));
}

void contract_run(void* state_ptr) {
    ContractState* cs = (ContractState*)state_ptr;
    if (!cs) return;
    if (cs->initialized && cs->current.enforced) {
        context_add_reward(0.2f, 0);
    }
}

void contract_cleanup(void* state_ptr) {
    (void)state_ptr;
}

void contract_define(ContractState* cs, const char* name, const char* input, const char* output, const char* failure_mode) {
    if (!cs || !name || !input || !output || !failure_mode) return;
    strncpy(cs->current.name, name, sizeof(cs->current.name) - 1);
    cs->current.name[sizeof(cs->current.name) - 1] = '\0';
    strncpy(cs->current.input, input, sizeof(cs->current.input) - 1);
    cs->current.input[sizeof(cs->current.input) - 1] = '\0';
    strncpy(cs->current.output, output, sizeof(cs->current.output) - 1);
    cs->current.output[sizeof(cs->current.output) - 1] = '\0';
    strncpy(cs->current.failure_mode, failure_mode, sizeof(cs->current.failure_mode) - 1);
    cs->current.failure_mode[sizeof(cs->current.failure_mode) - 1] = '\0';
    cs->current.enforced = 0;
    cs->initialized = 1;
}

void contract_set_enforced(ContractState* cs, int enforced) {
    if (!cs) return;
    cs->current.enforced = enforced ? 1 : 0;
}

const ContractDescriptor* contract_descriptor(ContractState* cs) {
    if (!cs || !cs->initialized) return NULL;
    return &cs->current;
}

ContractState* contract_module_state(void) {
    return &state;
}

Module* contract_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "contract", &state, contract_init, contract_run, contract_cleanup);
    }
    return &m;
}
