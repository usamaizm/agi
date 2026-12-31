#ifndef CHECKED_ALLOCATION_H
#define CHECKED_ALLOCATION_H

/*
 * checked_allocation.h — budgeted, owner-accounted allocation
 * (docs/RESOURCE_GOVERNOR.md).
 *
 * checked_alloc.h is the header-only reporting wrapper layer
 * (xmalloc/xcalloc/xrealloc report AGI_ERR_NOMEM, never abort).
 * This module sits above it and adds what a wrapper cannot:
 * a per-allocation size limit, a live-byte ceiling, per-owner
 * accounting, overflow-checked count*size, and an optional
 * charge against resource_governor's byte ceiling. Every
 * refusal is NULL with the failure counted; nothing is
 * allocated past a limit and no accounting is spent on a
 * refused request.
 *
 * Pointers returned here must be released with
 * checked_allocation_free() on the same state. Freeing a
 * pointer from another state, or one whose header was
 * corrupted, rejects and frees nothing. Cleanup with live
 * allocations leaves the state intact: leaks stay visible in
 * the accounting instead of being forgotten.
 */

#include "module.h"
#include "port.h"
#include "resource_governor.h"
#include <stddef.h>
#include <stdint.h>

#define CHECKED_ALLOCATION_MAX_OWNERS 64
#define CHECKED_ALLOCATION_OWNER_NAME_MAX 32
#define CHECKED_ALLOCATION_DEFAULT_MAX_SINGLE (16ULL * 1024ULL * 1024ULL)
#define CHECKED_ALLOCATION_DEFAULT_CEILING (64ULL * 1024ULL * 1024ULL)

typedef struct {
    char owner_name[CHECKED_ALLOCATION_OWNER_NAME_MAX];
    uint64_t live_allocations;
    uint64_t live_bytes;
    uint64_t total_allocations;
    uint64_t total_bytes;
    uint64_t peak_bytes;
    uint64_t failures;
} CheckedAllocationOwner;

typedef struct CheckedAllocationState {
    CheckedAllocationOwner owners[CHECKED_ALLOCATION_MAX_OWNERS];
    int owner_count;
    uint64_t live_allocations;
    uint64_t live_bytes;
    uint64_t peak_bytes;
    uint64_t total_allocations;
    uint64_t total_bytes;
    uint64_t failures;
    uint64_t invalid_frees;
    uint64_t max_single_bytes;
    uint64_t ceiling_bytes;
    ResourceGovernorState* governor; /* optional extra byte gate */
    int initialized;
} CheckedAllocationState;

typedef struct {
    uint64_t live_allocations;
    uint64_t live_bytes;
    uint64_t peak_bytes;
    uint64_t total_allocations;
    uint64_t total_bytes;
    uint64_t failures;
    uint64_t invalid_frees;
    uint64_t max_single_bytes;
    uint64_t ceiling_bytes;
    int owner_count;
    int governor_attached;
} CheckedAllocationSnapshot;

void checked_allocation_init(void* state);
void checked_allocation_run(void* state);
void checked_allocation_cleanup(void* state);

/* Attach (or detach with NULL) a governor whose byte ceiling
 * every allocation also charges. The module singleton attaches
 * to the resource_governor singleton at init. */
int checked_allocation_attach_governor(CheckedAllocationState* state,
                                       ResourceGovernorState* governor);

/* Exact limits: both > 0 and max_single <= ceiling. Lowering
 * the ceiling below live bytes is allowed; new allocations
 * are denied until live bytes fall below it. */
int checked_allocation_set_limits(CheckedAllocationState* state,
                                  uint64_t max_single_bytes,
                                  uint64_t ceiling_bytes);

/* Owner name must fit whole (1..31 chars). Zero bytes denies:
 * a zero-size allocation has no owner-visible storage. */
void* checked_allocation_alloc(CheckedAllocationState* state,
                               const char* owner_name, size_t bytes);
void* checked_allocation_calloc(CheckedAllocationState* state,
                                const char* owner_name,
                                size_t count, size_t size);
char* checked_allocation_strdup(CheckedAllocationState* state,
                                const char* owner_name,
                                const char* text);

/* ptr NULL acts as alloc. new_bytes 0 frees and returns NULL.
 * Owner must match the allocation's owner. Growth charges the
 * delta before reallocating; on any failure the original
 * block and its accounting are untouched. */
void* checked_allocation_realloc(CheckedAllocationState* state,
                                 const char* owner_name, void* ptr,
                                 size_t new_bytes);

/* NULL is a successful no-op. Foreign or corrupted pointers
 * reject (-1), count as invalid frees, and free nothing. */
int checked_allocation_free(CheckedAllocationState* state, void* ptr);

int checked_allocation_snapshot(const CheckedAllocationState* state,
                                CheckedAllocationSnapshot* out);
int checked_allocation_owner_snapshot(
    const CheckedAllocationState* state, const char* owner_name,
    CheckedAllocationOwner* out);

/* Binary MSG_REQUEST command payload. Allocation itself is
 * never done by message (a pointer cannot cross the port);
 * messages configure limits and reset settled counters.
 * Local origin only; unused fields must be zero. */
#define CHECKED_ALLOCATION_COMMAND_MAGIC 0x43414c4cu /* "CALC" */

typedef enum {
    CHECKED_ALLOCATION_COMMAND_SET_LIMITS = 1,
    CHECKED_ALLOCATION_COMMAND_RESET_COUNTERS
} CheckedAllocationCommand;

typedef struct {
    uint32_t magic;
    uint32_t command;
    uint64_t max_single_bytes;
    uint64_t ceiling_bytes;
} CheckedAllocationCommandMsg;

int checked_allocation_handle_message(const Message* msg);

CheckedAllocationState* checked_allocation_module_state(void);
Module* checked_allocation_module(void);

#endif
