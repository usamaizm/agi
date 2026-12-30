#include "contract.h"
#include "memory_safety.h"
#include <string.h>

static ContractState state = {0};

/* Text NUL-terminated within the field, zero-padded past
 * the NUL; empty only where allow_empty. */
static int contract_padded_field(const char* field, size_t size,
                                 int allow_empty) {
    size_t i = 0;
    while (i < size && field[i] != '\0') i++;
    if (i == size || (i == 0 && !allow_empty)) return 0;
    for (i++; i < size; i++) {
        if (field[i] != '\0') return 0;
    }
    return 1;
}

static int contract_fits(const char* text, size_t size,
                         int allow_empty) {
    return text && (allow_empty || text[0] != '\0') &&
           strlen(text) < size;
}

void contract_init(void* state_ptr) {
    ContractState* cs = (ContractState*)state_ptr;
    if (cs) memset(cs, 0, sizeof(*cs));
}

void contract_run(void* state_ptr) {
    /* Ticking enforces nothing. */
    (void)state_ptr;
}

void contract_cleanup(void* state_ptr) {
    ContractState* cs = (ContractState*)state_ptr;
    if (cs) memset(cs, 0, sizeof(*cs));
}

void contract_define(ContractState* cs, const char* name, const char* input, const char* output, const char* failure_mode) {
    if (!cs || !contract_fits(name, sizeof(cs->current.name), 0) ||
        !contract_fits(input, sizeof(cs->current.input), 1) ||
        !contract_fits(output, sizeof(cs->current.output), 1) ||
        !contract_fits(failure_mode, sizeof(cs->current.failure_mode), 1)) {
        return;
    }
    memset(&cs->current, 0, sizeof(cs->current));
    safe_strcpy(cs->current.name, name, sizeof(cs->current.name));
    safe_strcpy(cs->current.input, input, sizeof(cs->current.input));
    safe_strcpy(cs->current.output, output, sizeof(cs->current.output));
    safe_strcpy(cs->current.failure_mode, failure_mode, sizeof(cs->current.failure_mode));
    cs->initialized = 1;
}

void contract_set_enforced(ContractState* cs, int enforced) {
    if (!cs || !cs->initialized ||
        (enforced != 0 && enforced != 1)) {
        return;
    }
    cs->current.enforced = enforced;
}

const ContractDescriptor* contract_descriptor(ContractState* cs) {
    if (!cs || !cs->initialized) return NULL;
    return &cs->current;
}

int contract_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(ContractReportMsg)) {
        return -1;
    }
    ContractReportMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    if (!contract_padded_field(payload.name, sizeof(payload.name), 0) ||
        !contract_padded_field(payload.input, sizeof(payload.input), 1) ||
        !contract_padded_field(payload.output, sizeof(payload.output), 1) ||
        !contract_padded_field(payload.failure_mode,
                               sizeof(payload.failure_mode), 1) ||
        (payload.enforced != 0 && payload.enforced != 1)) {
        return -1;
    }
    memset(&state.current, 0, sizeof(state.current));
    safe_strcpy(state.current.name, payload.name, sizeof(state.current.name));
    safe_strcpy(state.current.input, payload.input, sizeof(state.current.input));
    safe_strcpy(state.current.output, payload.output, sizeof(state.current.output));
    safe_strcpy(state.current.failure_mode, payload.failure_mode, sizeof(state.current.failure_mode));
    state.current.enforced = payload.enforced;
    state.initialized = 1;
    return 0;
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
