#ifndef CONSTRUCT_H
#define CONSTRUCT_H

#include "module.h"
#include "port.h"
#include <stdint.h>

typedef struct {
    int construction_count;
    int destruction_count;
    int active_objects;
    int last_constructed_id;
    char last_type[64];
} ConstructState;

void construct_init(void* state);
void construct_run(void* state);
void construct_cleanup(void* state);

/* Records a construction and returns its sequential id, or -1
 * with state untouched. Type nonempty, recorded whole, never
 * truncated. initial_value is not stored (no object exists). */
int construct_create(ConstructState* cs, const char* type, int initial_value);
/* Records a destruction of a constructed id while objects
 * remain active; unknown ids and destroying with none active
 * reject (-1) with state untouched. */
int construct_destroy(ConstructState* cs, int object_id);
/* Active count, or -1 on NULL (never an invented 0). */
int construct_active_count(ConstructState* cs);
const char* construct_last_type(ConstructState* cs);

/* Binary MSG_NOTIFY payload: producer-reported totals,
 * recorded exactly; nothing is constructed or destroyed by
 * message. Counts >= 0 with active_objects exactly
 * construction_count - destruction_count, last_constructed_id
 * exactly construction_count (ids are sequential from 1), and
 * last_type zero-padded, nonempty exactly while
 * construction_count > 0. */
typedef struct {
    int32_t construction_count;
    int32_t destruction_count;
    int32_t active_objects;
    int32_t last_constructed_id;
    char last_type[64]; /* zero-padded */
} ConstructReportMsg;

/* Real handler (dummy-handler tranche 31): MSG_NOTIFY
 * ConstructReportMsg records the producer-reported totals
 * exactly. Unknown types and malformed payloads reject (-1)
 * with state untouched. */
int construct_handle_message(const Message* msg);

ConstructState* construct_module_state(void);
Module* construct_module(void);

#endif
