#ifndef VOID_POINTER_H
#define VOID_POINTER_H

#include "module.h"
#include "port.h"
#include <stddef.h>
#include <stdint.h>

#define VOID_PTR_ADD(ptr, offset) ((void*)((char*)(ptr) + (offset)))
#define VOID_PTR_DIFF(a, b) ((int)((char*)(a) - (char*)(b)))

typedef struct {
    char buffer[64];
    int writes;
    int reads;
    int last_offset; /* -1 none, else 0..60 */
} VoidPointerState;

void void_pointer_init(void* state);
void void_pointer_run(void* state);
void void_pointer_cleanup(void* state);

/* Int access requires the whole int inside the 64-byte
 * buffer: offset 0..60, via memcpy (unaligned-safe).
 * Write returns the destination or NULL untouched;
 * read returns the value, or -1 on error without
 * counting (indistinguishable from a stored -1). */
void* void_pointer_write(VoidPointerState* vps, int offset, int value);
int void_pointer_read(VoidPointerState* vps, int offset);
/* Pointer only, offset 0..63; changes no state. */
void* void_pointer_at(VoidPointerState* vps, int offset);

/* Binary MSG_NOTIFY payload for
 * void_pointer_handle_message: producer-reported
 * counters, recorded exactly; buffer contents are not
 * carried and are zeroed, never fabricated. last_offset
 * is -1 when writes == reads == 0, else 0..60. */
typedef struct {
    int32_t writes;      /* >= 0, as reported */
    int32_t reads;       /* >= 0, as reported */
    int32_t last_offset; /* -1 none, else 0..60 */
} VoidPointerReportMsg;

/* Real handler (dummy-handler tranche 28): MSG_NOTIFY
 * VoidPointerReportMsg records the producer-reported
 * counters exactly and zeroes the unreported buffer.
 * Unknown types and malformed payloads reject (-1)
 * with state untouched. */
int void_pointer_handle_message(const Message* msg);

VoidPointerState* void_pointer_module_state(void);
Module* void_pointer_module(void);

#endif
