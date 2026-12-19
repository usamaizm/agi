#ifndef STRUCT_H
#define STRUCT_H

#include "module.h"
#include "port.h"
#include <stddef.h>
#include <stdint.h>

#define STRUCT_NAME_MAX 64

typedef struct {
    char name[STRUCT_NAME_MAX];
    size_t size_bytes;
    int field_count;
    int packed;
} StructDescriptor;

typedef struct {
    StructDescriptor current;
    int initialized;
} StructState;

void struct_init(void* state);
void struct_run(void* state);
void struct_cleanup(void* state);

/* Records exactly: an empty/over-long name, a negative
 * field count, or fields with zero size is a no-op (never
 * truncated into a collision). The packed flag resets
 * instead of carrying over stale. */
void struct_define(StructState* ss, const char* name, size_t size_bytes, int field_count);
/* Exactly 0/1 on a defined struct; never coerced. */
void struct_set_packed(StructState* ss, int packed);
const StructDescriptor* struct_descriptor(StructState* ss);

/* Binary MSG_NOTIFY payload for struct_handle_message
 * and structs_handle_message: one producer-reported
 * struct descriptor, recorded exactly; size and packing
 * are the producer's assertions only. */
typedef struct {
    char name[STRUCT_NAME_MAX]; /* nonempty, zero-padded */
    uint64_t size_bytes;        /* > 0 when field_count > 0 */
    int32_t field_count;        /* >= 0 */
    int32_t packed;             /* exactly 0/1 */
} StructReportMsg;

/* Real handler (dummy-handler tranche 21): MSG_NOTIFY
 * StructReportMsg records the producer-reported
 * descriptor exactly. Unknown types and malformed
 * payloads reject (-1) with state untouched. */
int struct_handle_message(const Message* msg);

StructState* struct_module_state(void);
Module* struct_module(void);

#endif
