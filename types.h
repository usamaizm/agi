#ifndef TYPES_H
#define TYPES_H

#include "type.h"

#define TYPES_MAX 256

typedef struct {
    TypeDescriptor entries[TYPES_MAX];
    int type_count;
    int pointer_type_count;
} TypesState;

void types_init(void* state);
void types_run(void* state);
void types_cleanup(void* state);

/* Appends exactly: an invalid descriptor, a duplicate
 * name, and a full table reject (-1) instead of silently
 * replacing an entry; pointer_type_count is exact on
 * append. */
int types_add(TypesState* ts, const TypeDescriptor* descriptor);
const TypeDescriptor* types_find(TypesState* ts, const char* name);
int types_count(TypesState* ts);

/* Real handler (dummy-handler tranche 22): MSG_NOTIFY
 * TypeReportMsg appends the producer-reported
 * descriptor exactly. Unknown types and malformed
 * payloads reject (-1) with state untouched. */
int types_handle_message(const Message* msg);

TypesState* types_module_state(void);
Module* types_module(void);

#endif
