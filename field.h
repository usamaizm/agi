#ifndef FIELD_H
#define FIELD_H

#include "module.h"
#include "port.h"
#include <stddef.h>
#include <stdint.h>

#define FIELD_NAME_MAX 64
#define FIELD_TYPE_MAX 64

typedef struct {
    char name[FIELD_NAME_MAX];
    char type_name[FIELD_TYPE_MAX];
    size_t offset_bytes;
    size_t size_bytes;
    int mutable_flag;
} FieldDescriptor;

typedef struct {
    FieldDescriptor current;
    int initialized;
} FieldState;

void field_init(void* state);
void field_run(void* state);
void field_cleanup(void* state);

/* Records exactly: an empty/over-long name or type name,
 * or a zero size, is a no-op (never truncated into a
 * collision). The mutable flag resets instead of
 * carrying over stale. */
void field_define(FieldState* fs, const char* name, const char* type_name, size_t offset_bytes, size_t size_bytes);
/* Exactly 0/1 on a defined field; never coerced. */
void field_set_mutable(FieldState* fs, int mutable_flag);
const FieldDescriptor* field_descriptor(FieldState* fs);

/* Binary MSG_NOTIFY payload for field_handle_message
 * and fields_handle_message: one producer-reported
 * field descriptor, recorded exactly; layout is the
 * producer's assertion only. */
typedef struct {
    char name[FIELD_NAME_MAX];      /* nonempty, zero-padded */
    char type_name[FIELD_TYPE_MAX]; /* nonempty, zero-padded */
    uint64_t offset_bytes;          /* as reported */
    uint64_t size_bytes;            /* > 0 */
    int32_t mutable_flag;           /* exactly 0/1 */
} FieldReportMsg;

/* Real handler (dummy-handler tranche 22): MSG_NOTIFY
 * FieldReportMsg records the producer-reported
 * descriptor exactly. Unknown types and malformed
 * payloads reject (-1) with state untouched. */
int field_handle_message(const Message* msg);

FieldState* field_module_state(void);
Module* field_module(void);

#endif
