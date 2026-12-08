#include "shared_memory_os.h"

#include <stdint.h>
#include <string.h>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#else
#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>
#endif

#define SHARED_MEMORY_OS_MAGIC UINT64_C(0x41474953484D3031)

typedef struct {
    uint64_t magic;
    uint64_t size;
} SharedMemoryOsHeader;

static int valid_name(const char *name) {
    size_t i, length;
    if (!name || !name[0]) return 0;
    length = strlen(name);
    if (length > SHARED_MEMORY_OS_NAME_MAX) return 0;
    for (i = 0; i < length; ++i) {
        char c = name[i];
        if (!((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
              (c >= '0' && c <= '9') || c == '.' || c == '_' || c == '-'))
            return 0;
    }
    return 1;
}

static int make_os_name(const char *name, char *output, size_t capacity) {
#ifdef _WIN32
    const char prefix[] = "Local\\AGI_";
#else
    const char prefix[] = "/agi_";
#endif
    size_t prefix_size = sizeof(prefix) - 1u;
    size_t name_size = strlen(name);
    if (prefix_size + name_size + 1u > capacity) return 0;
    memcpy(output, prefix, prefix_size);
    memcpy(output + prefix_size, name, name_size + 1u);
    return 1;
}

static void clear_handle(SharedMemoryOsHandle *handle) {
    memset(handle, 0, sizeof(*handle));
}

#ifdef _WIN32
static agi_status win_error_status(DWORD error) {
    if (error == ERROR_FILE_NOT_FOUND || error == ERROR_INVALID_NAME)
        return AGI_ERR_NOT_FOUND;
    if (error == ERROR_ALREADY_EXISTS) return AGI_ERR_STATE;
    if (error == ERROR_NOT_ENOUGH_MEMORY || error == ERROR_OUTOFMEMORY)
        return AGI_ERR_NOMEM;
    return AGI_ERR_IO;
}
#endif

agi_status shared_memory_os_create(const char *name, size_t size,
                                   SharedMemoryOsHandle *handle) {
    char os_name[SHARED_MEMORY_OS_NAME_MAX + 16];
    size_t total;
    SharedMemoryOsHeader *header;
    if (!valid_name(name) || !handle || size == 0 ||
        size > SIZE_MAX - sizeof(SharedMemoryOsHeader))
        return AGI_ERR_INVALID;
    total = sizeof(SharedMemoryOsHeader) + size;
#ifndef _WIN32
    if (total > (size_t)INT64_MAX) return AGI_ERR_INVALID;
#endif
    clear_handle(handle);
    if (!make_os_name(name, os_name, sizeof(os_name))) return AGI_ERR_INVALID;
#ifdef _WIN32
    {
        HANDLE mapping = CreateFileMappingA(INVALID_HANDLE_VALUE, NULL,
            PAGE_READWRITE, (DWORD)(((uint64_t)total) >> 32),
            (DWORD)((uint64_t)total), os_name);
        DWORD error;
        void *base;
        if (!mapping) return win_error_status(GetLastError());
        error = GetLastError();
        if (error == ERROR_ALREADY_EXISTS) {
            CloseHandle(mapping);
            return AGI_ERR_STATE;
        }
        base = MapViewOfFile(mapping, FILE_MAP_ALL_ACCESS, 0, 0, total);
        if (!base) {
            error = GetLastError();
            CloseHandle(mapping);
            return win_error_status(error);
        }
        handle->native_handle = (intptr_t)mapping;
        handle->mapping_base = base;
    }
#else
    {
        int fd = shm_open(os_name, O_CREAT | O_EXCL | O_RDWR, S_IRUSR | S_IWUSR);
        void *base;
        if (fd < 0) return errno == EEXIST ? AGI_ERR_STATE :
                           (errno == ENOMEM ? AGI_ERR_NOMEM : AGI_ERR_IO);
        if (ftruncate(fd, (off_t)total) != 0) {
            close(fd);
            shm_unlink(os_name);
            return errno == ENOSPC ? AGI_ERR_FULL : AGI_ERR_IO;
        }
        base = mmap(NULL, total, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
        if (base == MAP_FAILED) {
            close(fd);
            shm_unlink(os_name);
            return errno == ENOMEM ? AGI_ERR_NOMEM : AGI_ERR_IO;
        }
        handle->native_handle = (intptr_t)fd;
        handle->mapping_base = base;
    }
#endif
    header = (SharedMemoryOsHeader *)handle->mapping_base;
    header->magic = SHARED_MEMORY_OS_MAGIC;
    header->size = (uint64_t)size;
    handle->data = (unsigned char *)handle->mapping_base + sizeof(*header);
    handle->size = size;
    handle->mapping_size = total;
    handle->valid = 1;
    return AGI_OK;
}

agi_status shared_memory_os_open(const char *name,
                                 SharedMemoryOsHandle *handle) {
    char os_name[SHARED_MEMORY_OS_NAME_MAX + 16];
    SharedMemoryOsHeader *header;
    size_t total;
    void *base;
    if (!valid_name(name) || !handle) return AGI_ERR_INVALID;
    clear_handle(handle);
    if (!make_os_name(name, os_name, sizeof(os_name))) return AGI_ERR_INVALID;
#ifdef _WIN32
    {
        HANDLE mapping = OpenFileMappingA(FILE_MAP_ALL_ACCESS, FALSE, os_name);
        MEMORY_BASIC_INFORMATION info;
        if (!mapping) return win_error_status(GetLastError());
        base = MapViewOfFile(mapping, FILE_MAP_ALL_ACCESS, 0, 0, 0);
        if (!base) {
            DWORD error = GetLastError();
            CloseHandle(mapping);
            return win_error_status(error);
        }
        if (VirtualQuery(base, &info, sizeof(info)) == 0) {
            UnmapViewOfFile(base);
            CloseHandle(mapping);
            return AGI_ERR_IO;
        }
        total = (size_t)info.RegionSize;
        handle->native_handle = (intptr_t)mapping;
    }
#else
    {
        int fd = shm_open(os_name, O_RDWR, 0);
        struct stat info;
        if (fd < 0) return errno == ENOENT ? AGI_ERR_NOT_FOUND : AGI_ERR_IO;
        if (fstat(fd, &info) != 0 || info.st_size < (off_t)sizeof(*header)) {
            close(fd);
            return AGI_ERR_IO;
        }
        total = (size_t)info.st_size;
        base = mmap(NULL, total, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
        if (base == MAP_FAILED) {
            close(fd);
            return errno == ENOMEM ? AGI_ERR_NOMEM : AGI_ERR_IO;
        }
        handle->native_handle = (intptr_t)fd;
    }
#endif
    if (total < sizeof(*header)) {
#ifdef _WIN32
        UnmapViewOfFile(base);
        CloseHandle((HANDLE)handle->native_handle);
#else
        munmap(base, total);
        close((int)handle->native_handle);
#endif
        clear_handle(handle);
        return AGI_ERR_IO;
    }
    header = (SharedMemoryOsHeader *)base;
    if (header->magic != SHARED_MEMORY_OS_MAGIC ||
        header->size == 0 || header->size > SIZE_MAX - sizeof(*header) ||
        (size_t)header->size > total - sizeof(*header)) {
#ifdef _WIN32
        UnmapViewOfFile(base);
        CloseHandle((HANDLE)handle->native_handle);
#else
        munmap(base, total);
        close((int)handle->native_handle);
#endif
        clear_handle(handle);
        return AGI_ERR_IO;
    }
    handle->mapping_base = base;
    handle->data = (unsigned char *)base + sizeof(*header);
    handle->size = (size_t)header->size;
    handle->mapping_size = total;
    handle->valid = 1;
    return AGI_OK;
}

agi_status shared_memory_os_close(SharedMemoryOsHandle *handle) {
    if (!handle || !handle->valid || !handle->mapping_base)
        return AGI_ERR_STATE;
#ifdef _WIN32
    if (!UnmapViewOfFile(handle->mapping_base)) return AGI_ERR_IO;
    if (!CloseHandle((HANDLE)handle->native_handle)) return AGI_ERR_IO;
#else
    if (munmap(handle->mapping_base, handle->mapping_size) != 0)
        return AGI_ERR_IO;
    if (close((int)handle->native_handle) != 0) return AGI_ERR_IO;
#endif
    clear_handle(handle);
    return AGI_OK;
}

agi_status shared_memory_os_unlink(const char *name) {
    char os_name[SHARED_MEMORY_OS_NAME_MAX + 16];
    if (!valid_name(name) || !make_os_name(name, os_name, sizeof(os_name)))
        return AGI_ERR_INVALID;
#ifdef _WIN32
    /* Windows removes a named mapping when the final handle is closed.
     * There is no direct equivalent of POSIX shm_unlink. */
    (void)os_name;
    return AGI_ERR_STATE;
#else
    if (shm_unlink(os_name) == 0) return AGI_OK;
    return errno == ENOENT ? AGI_ERR_NOT_FOUND : AGI_ERR_IO;
#endif
}

size_t shared_memory_os_size(const SharedMemoryOsHandle *handle) {
    return handle && handle->valid ? handle->size : 0;
}

void *shared_memory_os_data(const SharedMemoryOsHandle *handle) {
    return handle && handle->valid ? handle->data : NULL;
}
