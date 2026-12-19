#ifndef CONTRACT_H
#define CONTRACT_H

#include "module.h"
#include "port.h"
#include <stdint.h>

#define CONTRACT_NAME_MAX 64
#define CONTRACT_TEXT_MAX 160
/* Message text fields are bounded so the payload fits
 * MAX_MESSAGE_SIZE; longer text remains recordable via
 * the explicit API. */
#define CONTRACT_MSG_TEXT_MAX 60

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

/* Records exactly: an empty/over-long name or an
 * over-long text field is a no-op (never truncated into
 * a collision); an empty text field is unreported. The
 * enforced flag resets instead of carrying over stale:
 * defining a contract does not enforce it. */
void contract_define(ContractState* cs, const char* name, const char* input, const char* output, const char* failure_mode);
/* Exactly 0/1 on a defined contract; never coerced. */
void contract_set_enforced(ContractState* cs, int enforced);
const ContractDescriptor* contract_descriptor(ContractState* cs);

/* Binary MSG_NOTIFY payload for contract_handle_message
 * and contracts_handle_message: one producer-reported
 * contract descriptor, recorded exactly; enforcement is
 * the producer's assertion only. */
typedef struct {
    char name[CONTRACT_NAME_MAX];             /* nonempty, zero-padded */
    char input[CONTRACT_MSG_TEXT_MAX];        /* may be empty, zero-padded */
    char output[CONTRACT_MSG_TEXT_MAX];       /* may be empty, zero-padded */
    char failure_mode[CONTRACT_MSG_TEXT_MAX]; /* may be empty, zero-padded */
    int32_t enforced;                         /* exactly 0/1 */
} ContractReportMsg;

/* Real handler (dummy-handler tranche 23): MSG_NOTIFY
 * ContractReportMsg records the producer-reported
 * descriptor exactly. Unknown types and malformed
 * payloads reject (-1) with state untouched. */
int contract_handle_message(const Message* msg);

ContractState* contract_module_state(void);
Module* contract_module(void);

#endif
