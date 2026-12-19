#ifndef OBJECT_H
#define OBJECT_H

#include "module.h"
#include "port.h"
#include <stdint.h>

#define OBJECT_NAME_MAX 64
#define OBJECT_TYPE_MAX 48
#define OBJECT_OWNER_MAX 32

typedef struct {
    int id;
    char name[OBJECT_NAME_MAX];
    char type[OBJECT_TYPE_MAX];
    char owner_module[OBJECT_OWNER_MAX];
    int active;
} ObjectDescriptor;

typedef struct {
    ObjectDescriptor current;
    int initialized;
} ObjectState;

void object_init(void* state);
void object_run(void* state);
void object_cleanup(void* state);

/* Records exactly: a non-positive id or an empty/over-long
 * name, type, or owner module is a no-op (never truncated
 * into a collision). Defining invents no activity: the
 * active flag resets instead of being set. */
void object_define(ObjectState* os, int id, const char* name, const char* type, const char* owner_module);
/* Exactly 0/1 on a defined object; never coerced. */
void object_set_active(ObjectState* os, int active);
const ObjectDescriptor* object_descriptor(ObjectState* os);

/* Binary MSG_NOTIFY payload for object_handle_message
 * and objects_handle_message: one producer-reported
 * object descriptor, recorded exactly; activity is the
 * producer's assertion only, and nothing is activated. */
typedef struct {
    int32_t id;                             /* >= 1 */
    char name[OBJECT_NAME_MAX];             /* nonempty, zero-padded */
    char type[OBJECT_TYPE_MAX];             /* nonempty, zero-padded */
    char owner_module[OBJECT_OWNER_MAX];    /* nonempty, zero-padded */
    int32_t active;                         /* exactly 0/1 */
} ObjectReportMsg;

/* Real handler (dummy-handler tranche 21): MSG_NOTIFY
 * ObjectReportMsg records the producer-reported
 * descriptor exactly. Unknown types and malformed
 * payloads reject (-1) with state untouched. */
int object_handle_message(const Message* msg);

ObjectState* object_module_state(void);
Module* object_module(void);

#endif
