#ifndef STRUCTS_H
#define STRUCTS_H

#include "struct.h"

#define STRUCTS_MAX 256

typedef struct {
    StructDescriptor entries[STRUCTS_MAX];
    int struct_count;
    int packed_count;
} StructsState;

void structs_init(void* state);
void structs_run(void* state);
void structs_cleanup(void* state);

/* Appends exactly: an invalid descriptor, a duplicate
 * name, and a full table reject (-1) instead of silently
 * replacing an entry; packed_count is exact on append. */
int structs_add(StructsState* ss, const StructDescriptor* descriptor);
const StructDescriptor* structs_find(StructsState* ss, const char* name);
/* Exactly 0/1 on a recorded struct; packed_count stays
 * exact. Anything else rejects (-1). */
int structs_set_packed(StructsState* ss, const char* name, int packed);
int structs_count(StructsState* ss);

/* Real handler (dummy-handler tranche 21): MSG_NOTIFY
 * StructReportMsg appends the producer-reported
 * descriptor exactly. Unknown types and malformed
 * payloads reject (-1) with state untouched. */
int structs_handle_message(const Message* msg);

StructsState* structs_module_state(void);
Module* structs_module(void);

#endif
