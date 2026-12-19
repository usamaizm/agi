#ifndef CONSTRUCTOR_H
#define CONSTRUCTOR_H

#include "module.h"
#include "port.h"
#include <stdint.h>

typedef struct {
    int registration_count;
    int auto_registered;
    int order_index;
} ConstructorState;

void constructor_init(void* state);
void constructor_run(void* state);
void constructor_cleanup(void* state);

/* Records one auto-registration exactly; a count that
 * would overflow is refused rather than wrapped. */
void constructor_auto_register(void);
int constructor_get_count(void);

/* Binary MSG_NOTIFY payload: producer-reported totals,
 * recorded exactly; nothing is registered by message.
 * Counts are >= 0, auto_registered is exactly 0/1 and
 * set exactly while a registration is reported, and
 * order_index names a reported registration (0 while
 * none is reported). */
typedef struct {
    int32_t registration_count; /* >= 0 */
    int32_t auto_registered;    /* exactly 0/1 */
    int32_t order_index;        /* < registration_count */
} ConstructorReportMsg;

/* Real handler (dummy-handler tranche 35): MSG_NOTIFY
 * ConstructorReportMsg records the producer-reported
 * totals exactly. Unknown types and malformed payloads
 * reject (-1) with state untouched. */
int constructor_handle_message(const Message* msg);

ConstructorState* constructor_module_state(void);
Module* constructor_module(void);

#endif
