#ifndef FLEX_ARRAY_H
#define FLEX_ARRAY_H

#include "module.h"
#include "port.h"
#include <stddef.h>
#include <stdint.h>

typedef struct {
    int count;
    int data[];
} FlexArrayInt;

typedef struct {
    int length;
    size_t total_size;
    int last_element;
    int creation_count;
} FlexArrayState;

void flex_array_init(void* state);
void flex_array_run(void* state);
void flex_array_cleanup(void* state);

/* Overflow-checked, zero-filled allocation; NULL for a
 * non-positive or overflowing count. The caller owns
 * the result and must free it exactly once. */
FlexArrayInt* flex_array_create(int count);
/* Element, or -1 on NULL/out-of-bounds, indistinguishable
 * from a stored -1 (signature has no error channel). */
int flex_array_get(FlexArrayInt* fa, int index);
/* 0 on free, -1 for NULL. A double free is a caller
 * error this signature cannot detect. */
int flex_array_free(FlexArrayInt* fa);
/* Exact allocation size, or 0 for a non-positive or
 * overflowing count. */
size_t flex_array_sizeof(int count);

/* Binary MSG_NOTIFY payload for flex_array_handle_message:
 * producer-reported totals, recorded exactly; nothing
 * is allocated by message. length 0 carries total_size
 * 0 and last_element 0; length > 0 carries the exact
 * sizeof(FlexArrayInt) + length * sizeof(int) and
 * creation_count > 0. */
typedef struct {
    int32_t length;         /* >= 0, as reported */
    int64_t total_size;     /* exact, as reported */
    int32_t last_element;   /* as reported */
    int32_t creation_count; /* >= 0, as reported */
} FlexArrayReportMsg;

/* Real handler (dummy-handler tranche 28): MSG_NOTIFY
 * FlexArrayReportMsg records the producer-reported
 * totals exactly. Unknown types and malformed payloads
 * reject (-1) with state untouched. */
int flex_array_handle_message(const Message* msg);

FlexArrayState* flex_array_module_state(void);
Module* flex_array_module(void);

#endif
