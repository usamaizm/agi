#ifndef TYPE_H
#define TYPE_H

#include "module.h"
#include "port.h"
#include <stddef.h>
#include <stdint.h>

#define TYPE_NAME_MAX 64
#define TYPE_KIND_MAX 32

typedef struct {
    char name[TYPE_NAME_MAX];
    char kind[TYPE_KIND_MAX];
    size_t size_bytes;
    int pointer_depth;
    int is_const;
} TypeDescriptor;

typedef struct {
    TypeDescriptor current;
    int initialized;
} TypeState;

void type_init(void* state);
void type_run(void* state);
void type_cleanup(void* state);

/* Records exactly: an empty/over-long name or kind is a
 * no-op (never truncated into a collision). The size is
 * recorded as reported (0 for a void/incomplete type);
 * pointer depth and constness reset instead of carrying
 * over stale. */
void type_define(TypeState* ts, const char* name, const char* kind, size_t size_bytes);
/* Non-negative depth on a defined type; a negative depth
 * or an undefined type is a no-op. */
void type_set_pointer_depth(TypeState* ts, int pointer_depth);
/* Exactly 0/1 on a defined type; never coerced. */
void type_set_const(TypeState* ts, int is_const);
const TypeDescriptor* type_descriptor(TypeState* ts);

/* Binary MSG_NOTIFY payload for type_handle_message
 * and types_handle_message: one producer-reported
 * type descriptor, recorded exactly. */
typedef struct {
    char name[TYPE_NAME_MAX]; /* nonempty, zero-padded */
    char kind[TYPE_KIND_MAX]; /* nonempty, zero-padded */
    uint64_t size_bytes;      /* as reported; 0 = void/incomplete */
    int32_t pointer_depth;    /* >= 0 */
    int32_t is_const;         /* exactly 0/1 */
} TypeReportMsg;

/* Real handler (dummy-handler tranche 22): MSG_NOTIFY
 * TypeReportMsg records the producer-reported
 * descriptor exactly. Unknown types and malformed
 * payloads reject (-1) with state untouched. */
int type_handle_message(const Message* msg);

TypeState* type_module_state(void);
Module* type_module(void);

#endif
