#ifndef FIELDS_H
#define FIELDS_H

#include "field.h"

#define FIELDS_MAX 512

typedef struct {
    FieldDescriptor entries[FIELDS_MAX];
    int field_count;
    size_t total_size_bytes;
} FieldsState;

void fields_init(void* state);
void fields_run(void* state);
void fields_cleanup(void* state);

/* Appends exactly: an invalid descriptor, a duplicate
 * name, a full table, and a total that would overflow
 * reject (-1) instead of silently replacing an entry or
 * wrapping; total_size_bytes is exact on append. */
int fields_add(FieldsState* fs, const FieldDescriptor* descriptor);
const FieldDescriptor* fields_find(FieldsState* fs, const char* name);
int fields_count(FieldsState* fs);

/* Real handler (dummy-handler tranche 22): MSG_NOTIFY
 * FieldReportMsg appends the producer-reported
 * descriptor exactly. Unknown types and malformed
 * payloads reject (-1) with state untouched. */
int fields_handle_message(const Message* msg);

FieldsState* fields_module_state(void);
Module* fields_module(void);

#endif
