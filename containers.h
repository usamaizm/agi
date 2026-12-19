#ifndef CONTAINERS_H
#define CONTAINERS_H

#include "module.h"
#include "container.h"
#include "port.h"
#include <stdint.h>

#define MAX_CONTAINERS 16

typedef struct {
    Container containers[MAX_CONTAINERS];
    int count;
    int active_index;
} ContainersState;

void containers_init(void* state);
void containers_run(void* state);
void containers_cleanup(void* state);

/* Adds a zero-filled container exactly as named; a name
 * that does not fit whole, a duplicate name, a zero
 * element size, or a byte size that would overflow
 * rejects with state untouched instead of truncating,
 * shadowing, or wrapping. */
int containers_add(ContainersState* cs, const char* name, size_t element_size, size_t initial_capacity);
/* A hit selects the entry (active_index); a miss leaves
 * the selection untouched. */
Container* containers_get(ContainersState* cs, const char* name);
Container* containers_get_by_index(ContainersState* cs, int index);
/* Removes exactly, keeping active_index pointing at the
 * same container (or -1 when it was the removed one). */
int containers_remove(ContainersState* cs, const char* name);
/* -1 on NULL instead of inventing an empty count. */
int containers_count(ContainersState* cs);

/* Binary MSG_NOTIFY payload: producer-reported descriptor
 * appended exactly; nothing is created by message and the
 * contents are unreported (data stays NULL, never
 * fabricated). The name is nonempty and zero-padded, a
 * duplicate name rejects, element_size > 0, capacity >=
 * count, and is_dynamic is exactly 0/1. */
typedef struct {
    char name[32];        /* nonempty, zero-padded */
    int64_t capacity;     /* >= count */
    int64_t count;        /* >= 0 */
    int64_t element_size; /* > 0 */
    int32_t is_dynamic;   /* exactly 0/1 */
} ContainersReportMsg;

/* Real handler (dummy-handler tranche 35): MSG_NOTIFY
 * ContainersReportMsg appends the producer-reported
 * descriptor exactly. Unknown types and malformed
 * payloads reject (-1) with state untouched. */
int containers_handle_message(const Message* msg);

ContainersState* containers_module_state(void);
Module* containers_module(void);

#endif
