#include "contracts.h"
#include <string.h>

static ContractsState state = {0};

/* Text NUL-terminated within the field, zero-padded past
 * the NUL; empty only where allow_empty. */
static int contracts_field(const char* field, size_t size,
                           int allow_empty) {
    size_t i = 0;
    while (i < size && field[i] != '\0') i++;
    if (i == size || (i == 0 && !allow_empty)) return 0;
    for (i++; i < size; i++) {
        if (field[i] != '\0') return 0;
    }
    return 1;
}

static int contracts_valid(const ContractDescriptor* d) {
    return d &&
           contracts_field(d->name, sizeof(d->name), 0) &&
           contracts_field(d->input, sizeof(d->input), 1) &&
           contracts_field(d->output, sizeof(d->output), 1) &&
           contracts_field(d->failure_mode, sizeof(d->failure_mode), 1) &&
           (d->enforced == 0 || d->enforced == 1);
}

static int contracts_count_valid(const ContractsState* cs) {
    return cs->contract_count >= 0 &&
           cs->contract_count <= CONTRACTS_MAX;
}

static void contracts_recount(ContractsState* cs) {
    cs->enforced_count = 0;
    for (int i = 0; i < cs->contract_count; i++) {
        if (cs->entries[i].enforced) cs->enforced_count++;
    }
}

void contracts_init(void* state_ptr) {
    ContractsState* cs = (ContractsState*)state_ptr;
    if (cs) memset(cs, 0, sizeof(*cs));
}

void contracts_run(void* state_ptr) {
    /* The derived count is exact on append; ticking only
     * recomputes the same exact value and enforces
     * nothing. */
    ContractsState* cs = (ContractsState*)state_ptr;
    if (cs && contracts_count_valid(cs)) contracts_recount(cs);
}

void contracts_cleanup(void* state_ptr) {
    ContractsState* cs = (ContractsState*)state_ptr;
    if (cs) memset(cs, 0, sizeof(*cs));
}

int contracts_add(ContractsState* cs, const ContractDescriptor* descriptor) {
    if (!cs || !contracts_valid(descriptor) ||
        !contracts_count_valid(cs) ||
        cs->contract_count >= CONTRACTS_MAX) {
        return -1;
    }
    for (int i = 0; i < cs->contract_count; i++) {
        if (strcmp(cs->entries[i].name, descriptor->name) == 0) {
            return -1;
        }
    }
    cs->entries[cs->contract_count] = *descriptor;
    if (descriptor->enforced) cs->enforced_count++;
    return cs->contract_count++;
}

const ContractDescriptor* contracts_find(ContractsState* cs, const char* name) {
    if (!cs || !name || !contracts_count_valid(cs)) return NULL;
    for (int i = 0; i < cs->contract_count; i++) {
        if (strcmp(cs->entries[i].name, name) == 0) return &cs->entries[i];
    }
    return NULL;
}

int contracts_set_enforced(ContractsState* cs, const char* name, int enforced) {
    if (!cs || !name || !contracts_count_valid(cs) ||
        (enforced != 0 && enforced != 1)) {
        return -1;
    }
    for (int i = 0; i < cs->contract_count; i++) {
        if (strcmp(cs->entries[i].name, name) == 0) {
            if (cs->entries[i].enforced != enforced) {
                cs->entries[i].enforced = enforced;
                cs->enforced_count += enforced ? 1 : -1;
            }
            return 0;
        }
    }
    return -1;
}

int contracts_count(ContractsState* cs) {
    return cs && contracts_count_valid(cs) ? cs->contract_count : 0;
}

int contracts_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(ContractReportMsg)) {
        return -1;
    }
    ContractReportMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    ContractDescriptor descriptor;
    memset(&descriptor, 0, sizeof(descriptor));
    memcpy(descriptor.name, payload.name, sizeof(descriptor.name));
    memcpy(descriptor.input, payload.input, sizeof(payload.input));
    memcpy(descriptor.output, payload.output, sizeof(payload.output));
    memcpy(descriptor.failure_mode, payload.failure_mode,
           sizeof(payload.failure_mode));
    descriptor.enforced = payload.enforced;
    return contracts_add(&state, &descriptor) < 0 ? -1 : 0;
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
