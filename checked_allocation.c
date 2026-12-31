#include "checked_allocation.h"

#include "checked_alloc.h"
#include "memory_safety.h"
#include <stddef.h>
#include <string.h>

#define CHECKED_ALLOCATION_MAGIC 0x43414c4c4f434154ULL /* "CALLOCAT" */

typedef struct {
    uint64_t magic;
    uint64_t bytes;
    CheckedAllocationState* state;
    char owner_name[CHECKED_ALLOCATION_OWNER_NAME_MAX];
} CheckedAllocationHeader;

/* Header padded to max alignment so the payload keeps the
 * alignment xmalloc would have given it. MSVC in C mode does
 * not provide max_align_t, so spell the alignment out with
 * fundamental types and pad the block to a 16-byte multiple:
 * the payload then stays 16-byte aligned wherever xmalloc
 * returns 16-byte aligned storage. */
typedef union {
    CheckedAllocationHeader header;
    long double alignment_ld;
    void* alignment_ptr;
    uint64_t alignment_u64;
    char padding[64];
} CheckedAllocationBlock;

_Static_assert(sizeof(CheckedAllocationBlock) % 16 == 0,
               "allocation header block must keep payload alignment");

static CheckedAllocationState allocation_state = {0};

static int state_valid(const CheckedAllocationState* state) {
    return state != NULL && state->initialized;
}

static int owner_name_valid(const char* owner_name) {
    if (!owner_name || owner_name[0] == '\0') return 0;
    return strlen(owner_name) < CHECKED_ALLOCATION_OWNER_NAME_MAX;
}

static CheckedAllocationOwner* find_owner(CheckedAllocationState* state,
                                          const char* owner_name) {
    for (int i = 0; i < state->owner_count; i++) {
        if (strcmp(state->owners[i].owner_name, owner_name) == 0) {
            return &state->owners[i];
        }
    }
    return NULL;
}

static CheckedAllocationOwner* ensure_owner(CheckedAllocationState* state,
                                            const char* owner_name) {
    CheckedAllocationOwner* owner = find_owner(state, owner_name);
    if (owner) return owner;
    if (state->owner_count >= CHECKED_ALLOCATION_MAX_OWNERS) {
        return NULL;
    }
    owner = &state->owners[state->owner_count];
    memset(owner, 0, sizeof(*owner));
    safe_strcpy(owner->owner_name, owner_name, sizeof(owner->owner_name));
    state->owner_count++;
    return owner;
}

void checked_allocation_init(void* state_ptr) {
    CheckedAllocationState* state = (CheckedAllocationState*)state_ptr;
    if (!state) return;
    if (state->initialized && state->live_allocations > 0) {
        return; /* never forget live accounting */
    }
    memset(state, 0, sizeof(*state));
    state->max_single_bytes = CHECKED_ALLOCATION_DEFAULT_MAX_SINGLE;
    state->ceiling_bytes = CHECKED_ALLOCATION_DEFAULT_CEILING;
    state->initialized = 1;
    if (state == &allocation_state) {
        state->governor = resource_governor_module_state();
    }
}

void checked_allocation_run(void* state_ptr) {
    /* No cycle work: live accounting is continuous. The run
     * callback exists for the module contract; it must not
     * reset counters behind live allocations. */
    (void)state_ptr;
}

void checked_allocation_cleanup(void* state_ptr) {
    CheckedAllocationState* state = (CheckedAllocationState*)state_ptr;
    if (!state) return;
    if (state->initialized && state->live_allocations > 0) {
        return; /* leaks stay visible, never forgotten */
    }
    memset(state, 0, sizeof(*state));
}

int checked_allocation_attach_governor(CheckedAllocationState* state,
                                       ResourceGovernorState* governor) {
    if (!state_valid(state)) return -1;
    if (state->live_allocations > 0 && governor != state->governor) {
        return -1; /* swapping gates mid-flight strands charges */
    }
    state->governor = governor;
    return 0;
}

int checked_allocation_set_limits(CheckedAllocationState* state,
                                  uint64_t max_single_bytes,
                                  uint64_t ceiling_bytes) {
    if (!state_valid(state) || max_single_bytes == 0 ||
        ceiling_bytes == 0 || max_single_bytes > ceiling_bytes) {
        return -1;
    }
    state->max_single_bytes = max_single_bytes;
    state->ceiling_bytes = ceiling_bytes;
    return 0;
}

static void record_failure(CheckedAllocationState* state,
                           CheckedAllocationOwner* owner) {
    state->failures++;
    if (owner) owner->failures++;
}

/* Precheck every budget before spending any of them. */
static int budgets_admit(CheckedAllocationState* state,
                         uint64_t bytes) {
    if (bytes == 0 || bytes > state->max_single_bytes) return 0;
    if (state->live_bytes > state->ceiling_bytes ||
        bytes > state->ceiling_bytes - state->live_bytes) {
        return 0;
    }
    return 1;
}

static void* allocate_block(CheckedAllocationState* state,
                            const char* owner_name, uint64_t bytes,
                            int zeroed) {
    if (!state_valid(state) || !owner_name_valid(owner_name)) {
        if (state_valid(state)) record_failure(state, NULL);
        return NULL;
    }
    CheckedAllocationOwner* owner = ensure_owner(state, owner_name);
    if (!owner || !budgets_admit(state, bytes)) {
        record_failure(state, owner);
        return NULL;
    }
    if (bytes > (uint64_t)SIZE_MAX - sizeof(CheckedAllocationBlock)) {
        record_failure(state, owner);
        return NULL;
    }
    if (state->governor &&
        resource_governor_charge_bytes(state->governor, bytes) != 0) {
        record_failure(state, owner);
        return NULL;
    }
    size_t total = sizeof(CheckedAllocationBlock) + (size_t)bytes;
    CheckedAllocationBlock* block =
        zeroed ? (CheckedAllocationBlock*)xcalloc(1, total)
               : (CheckedAllocationBlock*)xmalloc(total);
    if (!block) {
        if (state->governor) {
            resource_governor_release_bytes(state->governor, bytes);
        }
        record_failure(state, owner);
        return NULL;
    }
    block->header.magic = CHECKED_ALLOCATION_MAGIC;
    block->header.bytes = bytes;
    block->header.state = state;
    memset(block->header.owner_name, 0,
           sizeof(block->header.owner_name));
    safe_strcpy(block->header.owner_name, owner_name, sizeof(block->header.owner_name));

    state->live_allocations++;
    state->live_bytes += bytes;
    if (state->live_bytes > state->peak_bytes) {
        state->peak_bytes = state->live_bytes;
    }
    state->total_allocations++;
    state->total_bytes += bytes;
    owner->live_allocations++;
    owner->live_bytes += bytes;
    if (owner->live_bytes > owner->peak_bytes) {
        owner->peak_bytes = owner->live_bytes;
    }
    owner->total_allocations++;
    owner->total_bytes += bytes;
    return (void*)(block + 1);
}

void* checked_allocation_alloc(CheckedAllocationState* state,
                               const char* owner_name, size_t bytes) {
    return allocate_block(state, owner_name, (uint64_t)bytes, 0);
}

void* checked_allocation_calloc(CheckedAllocationState* state,
                                const char* owner_name,
                                size_t count, size_t size) {
    if (!state_valid(state)) return NULL;
    if (count == 0 || size == 0 || count > SIZE_MAX / size) {
        record_failure(state, NULL);
        return NULL;
    }
    return allocate_block(state, owner_name,
                          (uint64_t)(count * size), 1);
}

char* checked_allocation_strdup(CheckedAllocationState* state,
                                const char* owner_name,
                                const char* text) {
    if (!state_valid(state) || !text) {
        if (state_valid(state)) record_failure(state, NULL);
        return NULL;
    }
    size_t bytes = strlen(text) + 1;
    char* copy = (char*)allocate_block(state, owner_name,
                                       (uint64_t)bytes, 0);
    if (copy) memcpy(copy, text, bytes);
    return copy;
}

static CheckedAllocationBlock* block_of(void* ptr) {
    return ((CheckedAllocationBlock*)ptr) - 1;
}

static int header_valid(CheckedAllocationState* state,
                        const CheckedAllocationBlock* block) {
    return block->header.magic == CHECKED_ALLOCATION_MAGIC &&
           block->header.state == state &&
           block->header.bytes > 0 &&
           owner_name_valid(block->header.owner_name);
}

void* checked_allocation_realloc(CheckedAllocationState* state,
                                 const char* owner_name, void* ptr,
                                 size_t new_bytes) {
    if (!ptr) {
        return checked_allocation_alloc(state, owner_name, new_bytes);
    }
    if (!state_valid(state) || !owner_name_valid(owner_name)) {
        if (state_valid(state)) record_failure(state, NULL);
        return NULL;
    }
    CheckedAllocationBlock* block = block_of(ptr);
    if (!header_valid(state, block) ||
        strcmp(block->header.owner_name, owner_name) != 0) {
        record_failure(state, NULL);
        return NULL;
    }
    if (new_bytes == 0) {
        checked_allocation_free(state, ptr);
        return NULL;
    }
    uint64_t old_bytes = block->header.bytes;
    uint64_t target = (uint64_t)new_bytes;
    if (target == old_bytes) return ptr;
    CheckedAllocationOwner* owner = find_owner(state, owner_name);
    if (!owner || target > state->max_single_bytes ||
        target > (uint64_t)SIZE_MAX - sizeof(CheckedAllocationBlock)) {
        record_failure(state, owner);
        return NULL;
    }
    if (target > old_bytes) {
        uint64_t delta = target - old_bytes;
        if (state->live_bytes > state->ceiling_bytes ||
            delta > state->ceiling_bytes - state->live_bytes) {
            record_failure(state, owner);
            return NULL;
        }
        if (state->governor &&
            resource_governor_charge_bytes(state->governor,
                                           delta) != 0) {
            record_failure(state, owner);
            return NULL;
        }
    }
    size_t total = sizeof(CheckedAllocationBlock) + (size_t)target;
    CheckedAllocationBlock* moved =
        (CheckedAllocationBlock*)xrealloc(block, total);
    if (!moved) {
        if (target > old_bytes && state->governor) {
            resource_governor_release_bytes(state->governor,
                                            target - old_bytes);
        }
        record_failure(state, owner);
        return NULL; /* original block and accounting untouched */
    }
    if (target < old_bytes && state->governor) {
        resource_governor_release_bytes(state->governor,
                                        old_bytes - target);
    }
    moved->header.bytes = target;
    if (target > old_bytes) {
        state->live_bytes += target - old_bytes;
        owner->live_bytes += target - old_bytes;
    } else {
        state->live_bytes -= old_bytes - target;
        owner->live_bytes -= old_bytes - target;
    }
    if (state->live_bytes > state->peak_bytes) {
        state->peak_bytes = state->live_bytes;
    }
    if (owner->live_bytes > owner->peak_bytes) {
        owner->peak_bytes = owner->live_bytes;
    }
    return (void*)(moved + 1);
}

int checked_allocation_free(CheckedAllocationState* state, void* ptr) {
    if (!ptr) return 0;
    if (!state_valid(state)) return -1;
    CheckedAllocationBlock* block = block_of(ptr);
    if (!header_valid(state, block)) {
        state->invalid_frees++;
        return -1;
    }
    CheckedAllocationOwner* owner =
        find_owner(state, block->header.owner_name);
    if (!owner || owner->live_allocations == 0 ||
        owner->live_bytes < block->header.bytes ||
        state->live_allocations == 0 ||
        state->live_bytes < block->header.bytes) {
        state->invalid_frees++;
        return -1;
    }
    uint64_t bytes = block->header.bytes;
    block->header.magic = 0;
    block->header.bytes = 0;
    block->header.state = NULL;
    state->live_allocations--;
    state->live_bytes -= bytes;
    owner->live_allocations--;
    owner->live_bytes -= bytes;
    if (state->governor) {
        resource_governor_release_bytes(state->governor, bytes);
    }
    free(block);
    return 0;
}

int checked_allocation_snapshot(const CheckedAllocationState* state,
                                CheckedAllocationSnapshot* out) {
    if (!state_valid(state) || !out) return -1;
    memset(out, 0, sizeof(*out));
    out->live_allocations = state->live_allocations;
    out->live_bytes = state->live_bytes;
    out->peak_bytes = state->peak_bytes;
    out->total_allocations = state->total_allocations;
    out->total_bytes = state->total_bytes;
    out->failures = state->failures;
    out->invalid_frees = state->invalid_frees;
    out->max_single_bytes = state->max_single_bytes;
    out->ceiling_bytes = state->ceiling_bytes;
    out->owner_count = state->owner_count;
    out->governor_attached = state->governor != NULL;
    return 0;
}

int checked_allocation_owner_snapshot(
    const CheckedAllocationState* state, const char* owner_name,
    CheckedAllocationOwner* out) {
    if (!state_valid(state) || !owner_name_valid(owner_name) || !out) {
        return -1;
    }
    for (int i = 0; i < state->owner_count; i++) {
        if (strcmp(state->owners[i].owner_name, owner_name) == 0) {
            *out = state->owners[i];
            return 0;
        }
    }
    return -1;
}

int checked_allocation_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_REQUEST || msg->is_remote ||
        msg->size != sizeof(CheckedAllocationCommandMsg)) {
        return -1;
    }
    CheckedAllocationCommandMsg command;
    memcpy(&command, msg->data, sizeof(command));
    if (command.magic != CHECKED_ALLOCATION_COMMAND_MAGIC) return -1;
    CheckedAllocationState* state = checked_allocation_module_state();
    switch ((CheckedAllocationCommand)command.command) {
        case CHECKED_ALLOCATION_COMMAND_SET_LIMITS:
            return checked_allocation_set_limits(
                state, command.max_single_bytes, command.ceiling_bytes);
        case CHECKED_ALLOCATION_COMMAND_RESET_COUNTERS:
            if (command.max_single_bytes != 0 ||
                command.ceiling_bytes != 0 ||
                !state_valid(state) ||
                state->live_allocations > 0) {
                return -1;
            }
            state->peak_bytes = 0;
            state->total_allocations = 0;
            state->total_bytes = 0;
            state->failures = 0;
            state->invalid_frees = 0;
            for (int i = 0; i < state->owner_count; i++) {
                state->owners[i].total_allocations = 0;
                state->owners[i].total_bytes = 0;
                state->owners[i].peak_bytes = 0;
                state->owners[i].failures = 0;
            }
            return 0;
        default:
            return -1;
    }
}

CheckedAllocationState* checked_allocation_module_state(void) {
    return &allocation_state;
}

Module* checked_allocation_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "checked_allocation", &allocation_state,
                      checked_allocation_init, checked_allocation_run,
                      checked_allocation_cleanup);
    }
    return &m;
}
