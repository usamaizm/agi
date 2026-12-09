#include "shared_memory.h"

#include <stdatomic.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    char name[SHARED_MEMORY_NAME_MAX + 1];
    unsigned char *data;
    size_t size;
    size_t references;
    uint32_t generation;
    int active;
    int unlinked;
} SharedRegion;

static SharedRegion regions[SHARED_MEMORY_MAX_REGIONS];
static atomic_flag region_lock = ATOMIC_FLAG_INIT;

static void lock_regions(void) {
    while (atomic_flag_test_and_set_explicit(&region_lock, memory_order_acquire)) { }
}

static void unlock_regions(void) {
    atomic_flag_clear_explicit(&region_lock, memory_order_release);
}

static int valid_name(const char *name) {
    size_t length;
    if (!name || !name[0]) return 0;
    length = strlen(name);
    return length <= SHARED_MEMORY_NAME_MAX;
}

static SharedRegion *find_named(const char *name) {
    size_t i;
    for (i = 0; i < SHARED_MEMORY_MAX_REGIONS; ++i)
        if (regions[i].active && !regions[i].unlinked &&
            strcmp(regions[i].name, name) == 0)
            return &regions[i];
    return NULL;
}

static SharedRegion *find_handle(SharedMemoryHandle handle) {
    SharedRegion *region;
    if (handle.slot >= SHARED_MEMORY_MAX_REGIONS) return NULL;
    region = &regions[handle.slot];
    if (!region->active || region->generation != handle.generation ||
        region->references == 0) return NULL;
    return region;
}

static void release_region(SharedRegion *region) {
    if (region->references == 0 && region->unlinked) {
        free(region->data);
        region->data = NULL;
        region->name[0] = '\0';
        region->size = 0;
        region->active = 0;
        region->unlinked = 0;
    }
}

agi_status shared_memory_create(const char *name, size_t size,
                                SharedMemoryHandle *handle) {
    size_t i;
    unsigned char *data;
    if (!valid_name(name) || size == 0 || !handle) return AGI_ERR_INVALID;
    data = (unsigned char *)calloc(1, size);
    if (!data) return AGI_ERR_NOMEM;
    lock_regions();
    if (find_named(name)) {
        unlock_regions();
        free(data);
        return AGI_ERR_STATE;
    }
    for (i = 0; i < SHARED_MEMORY_MAX_REGIONS; ++i)
        if (!regions[i].active) break;
    if (i == SHARED_MEMORY_MAX_REGIONS) {
        unlock_regions();
        free(data);
        return AGI_ERR_FULL;
    }
    {
        uint32_t generation = regions[i].generation + 1u;
        if (generation == 0) generation = 1u;
        memset(&regions[i], 0, sizeof(regions[i]));
        regions[i].generation = generation;
        memcpy(regions[i].name, name, strlen(name) + 1u);
        regions[i].data = data;
        regions[i].size = size;
        regions[i].references = 1;
        regions[i].active = 1;
        handle->slot = (uint32_t)i;
        handle->generation = generation;
    }
    unlock_regions();
    return AGI_OK;
}

agi_status shared_memory_open(const char *name, SharedMemoryHandle *handle) {
    SharedRegion *region;
    size_t index;
    if (!valid_name(name) || !handle) return AGI_ERR_INVALID;
    lock_regions();
    region = find_named(name);
    if (!region) {
        unlock_regions();
        return AGI_ERR_NOT_FOUND;
    }
    if (region->references == SIZE_MAX) {
        unlock_regions();
        return AGI_ERR_FULL;
    }
    ++region->references;
    index = (size_t)(region - regions);
    handle->slot = (uint32_t)index;
    handle->generation = region->generation;
    unlock_regions();
    return AGI_OK;
}

agi_status shared_memory_close(SharedMemoryHandle *handle) {
    SharedRegion *region;
    if (!handle) return AGI_ERR_INVALID;
    lock_regions();
    region = find_handle(*handle);
    if (!region) {
        unlock_regions();
        return AGI_ERR_STATE;
    }
    --region->references;
    release_region(region);
    handle->slot = UINT32_MAX;
    handle->generation = 0;
    unlock_regions();
    return AGI_OK;
}

agi_status shared_memory_unlink(const char *name) {
    SharedRegion *region;
    if (!valid_name(name)) return AGI_ERR_INVALID;
    lock_regions();
    region = find_named(name);
    if (!region) {
        unlock_regions();
        return AGI_ERR_NOT_FOUND;
    }
    region->unlinked = 1;
    release_region(region);
    unlock_regions();
    return AGI_OK;
}

size_t shared_memory_size(SharedMemoryHandle handle) {
    SharedRegion *region;
    size_t size = 0;
    lock_regions();
    region = find_handle(handle);
    if (region) size = region->size;
    unlock_regions();
    return size;
}

agi_status shared_memory_read(SharedMemoryHandle handle, size_t offset,
                              void *destination, size_t size) {
    SharedRegion *region;
    if (size > 0 && !destination) return AGI_ERR_INVALID;
    lock_regions();
    region = find_handle(handle);
    if (!region) {
        unlock_regions();
        return AGI_ERR_STATE;
    }
    if (offset > region->size || size > region->size - offset) {
        unlock_regions();
        return AGI_ERR_INVALID;
    }
    if (size) memcpy(destination, region->data + offset, size);
    unlock_regions();
    return AGI_OK;
}

agi_status shared_memory_write(SharedMemoryHandle handle, size_t offset,
                               const void *source, size_t size) {
    SharedRegion *region;
    if (size > 0 && !source) return AGI_ERR_INVALID;
    lock_regions();
    region = find_handle(handle);
    if (!region) {
        unlock_regions();
        return AGI_ERR_STATE;
    }
    if (offset > region->size || size > region->size - offset) {
        unlock_regions();
        return AGI_ERR_INVALID;
    }
    if (size) memcpy(region->data + offset, source, size);
    unlock_regions();
    return AGI_OK;
}

void *shared_memory_data(SharedMemoryHandle handle) {
    SharedRegion *region;
    void *data = NULL;
    lock_regions();
    region = find_handle(handle);
    if (region) data = region->data;
    unlock_regions();
    return data;
}
