#ifndef OBJECTS_H
#define OBJECTS_H

#include "object.h"

#define OBJECTS_MAX 256

typedef struct {
    ObjectDescriptor entries[OBJECTS_MAX];
    int object_count;
    int active_count;
    int next_id;
} ObjectsState;

void objects_init(void* state);
void objects_run(void* state);
void objects_cleanup(void* state);

/* Appends exactly: an invalid descriptor (including a
 * non-positive id — no id is invented), a duplicate name
 * or id, and a full table reject (-1) instead of silently
 * replacing an entry; active_count is exact on append and
 * next_id stays ahead of every recorded id. */
int objects_add(ObjectsState* os, const ObjectDescriptor* descriptor);
const ObjectDescriptor* objects_find(ObjectsState* os, const char* name);
/* Exactly 0/1 on a recorded object; active_count stays
 * exact. Anything else rejects (-1). */
int objects_set_active(ObjectsState* os, const char* name, int active);
int objects_count(ObjectsState* os);

/* Real handler (dummy-handler tranche 21): MSG_NOTIFY
 * ObjectReportMsg appends the producer-reported
 * descriptor exactly. Unknown types and malformed
 * payloads reject (-1) with state untouched. */
int objects_handle_message(const Message* msg);

ObjectsState* objects_module_state(void);
Module* objects_module(void);

#endif
