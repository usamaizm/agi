#ifndef SHARED_MEMORY_OS_H
#define SHARED_MEMORY_OS_H

/* Cross-process named shared memory backed by the host operating system.
 * Names are limited to portable ASCII letters, digits, '.', '_' and '-'.
 * A handle owns one mapping and must not be copied or closed more than once. */
#include "error.h"
#include <stddef.h>
#include <stdint.h>

#define SHARED_MEMORY_OS_NAME_MAX 63

typedef struct {
    void *mapping_base;
    void *data;
    size_t size;
    size_t mapping_size;
    intptr_t native_handle;
    uint32_t valid;
} SharedMemoryOsHandle;

/* Create exclusively; fails with AGI_ERR_STATE if the name already exists. */
agi_status shared_memory_os_create(const char *name, size_t size,
                                   SharedMemoryOsHandle *handle);
/* Open a region created by another process. */
agi_status shared_memory_os_open(const char *name,
                                 SharedMemoryOsHandle *handle);
/* Close this process's mapping and native handle. */
agi_status shared_memory_os_close(SharedMemoryOsHandle *handle);
/* Remove the name. Existing mappings remain usable until closed. */
agi_status shared_memory_os_unlink(const char *name);
size_t shared_memory_os_size(const SharedMemoryOsHandle *handle);
void *shared_memory_os_data(const SharedMemoryOsHandle *handle);

#endif
