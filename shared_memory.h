#ifndef SHARED_MEMORY_H
#define SHARED_MEMORY_H

/* Named shared regions for AGI modules in the same process.
 * This implementation is process-local; it is not an OS shared-memory
 * mapping and does not provide cross-process or cross-machine access. */
#include "error.h"
#include <stddef.h>
#include <stdint.h>

#define SHARED_MEMORY_NAME_MAX 63
#define SHARED_MEMORY_MAX_REGIONS 32

typedef struct {
    uint32_t slot;
    uint32_t generation;
} SharedMemoryHandle;

/* Create a named region. Existing names are not overwritten. */
agi_status shared_memory_create(const char *name, size_t size,
                                SharedMemoryHandle *handle);
/* Open an existing, non-unlinked region. */
agi_status shared_memory_open(const char *name, SharedMemoryHandle *handle);
/* Close one handle reference. */
agi_status shared_memory_close(SharedMemoryHandle *handle);
/* Unlink a name; existing open handles remain valid until closed. */
agi_status shared_memory_unlink(const char *name);
/* Return region size or zero for an invalid handle. */
size_t shared_memory_size(SharedMemoryHandle handle);
/* Copy bytes with bounds checks. */
agi_status shared_memory_read(SharedMemoryHandle handle, size_t offset,
                              void *destination, size_t size);
agi_status shared_memory_write(SharedMemoryHandle handle, size_t offset,
                               const void *source, size_t size);
/* Direct pointer for high-throughput access. The handle must remain open;
 * callers are responsible for synchronizing concurrent direct accesses. */
void *shared_memory_data(SharedMemoryHandle handle);

#endif
