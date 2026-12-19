#ifndef CONTAINER_H
#define CONTAINER_H

#include "module.h"
#include "port.h"
#include <stddef.h>
#include <stdint.h>

typedef struct {
    char name[32];
    void* data;
    size_t capacity;
    size_t count;
    size_t element_size;
    int is_dynamic;
} Container;

typedef struct {
    Container c;
    int container_count;
    int resize_count;
} ContainerState;

void container_init(void* state);
void container_run(void* state);
void container_cleanup(void* state);

/* Creates a zero-filled container exactly as named; a name
 * that does not fit whole, a zero element size, or a byte
 * size that would overflow rejects with state untouched
 * instead of truncating or wrapping. A zero initial
 * capacity records the descriptor with no allocation yet.
 * Re-creating frees the previous allocation only after the
 * new one succeeds. */
int container_create(ContainerState* cs, const char* name, size_t element_size, size_t initial_capacity);
/* Frees any allocation and clears the descriptor; the
 * creation/resize totals are history and stay recorded. */
int container_destroy(ContainerState* cs);
void* container_get(ContainerState* cs, size_t index);
int container_set(ContainerState* cs, size_t index, const void* element);
/* Appends exactly; a descriptor reported by message with
 * unreported contents (count > 0, no allocation) refuses
 * rather than fabricating the earlier elements. */
int container_push(ContainerState* cs, const void* element);
int container_pop(ContainerState* cs, void* out);
/* Resizes exactly (count truncates to a smaller capacity);
 * byte-size and count overflow reject untouched. */
int container_resize(ContainerState* cs, size_t new_capacity);
/* SIZE_MAX on NULL instead of inventing an empty count. */
size_t container_count(ContainerState* cs);
const char* container_name(ContainerState* cs);

/* Binary MSG_NOTIFY payload: producer-reported descriptor,
 * recorded exactly; nothing is created by message and the
 * contents are unreported (data stays NULL, never
 * fabricated). An empty name reports no container, with a
 * zero descriptor; a nonempty name requires element_size
 * > 0, capacity >= count, is_dynamic exactly 0/1, and at
 * least one reported creation. */
typedef struct {
    char name[32];           /* zero-padded */
    int64_t capacity;        /* >= count */
    int64_t count;           /* >= 0 */
    int64_t element_size;    /* > 0 with a name */
    int32_t is_dynamic;      /* exactly 0/1 */
    int32_t container_count; /* >= 0 */
    int32_t resize_count;    /* >= 0 */
} ContainerReportMsg;

/* Real handler (dummy-handler tranche 35): MSG_NOTIFY
 * ContainerReportMsg records the producer-reported
 * descriptor exactly. Unknown types and malformed
 * payloads reject (-1) with state untouched. */
int container_handle_message(const Message* msg);

ContainerState* container_module_state(void);
Module* container_module(void);

#endif
