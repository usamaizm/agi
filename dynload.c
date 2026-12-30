#include "dynload.h"
#include "memory_safety.h"

#include <string.h>

/*
 * Dynamic loading beside node_bus: platform open/resolve/close,
 * ABI validation, and the register/unregister ordering that keeps
 * handler pointers from outliving the library behind them. See
 * dynload.h for the trust boundary — loading is privileged and
 * caller-gated; nothing here scans, searches, or auto-loads.
 */

#if defined(_WIN32)
#define DYNLOAD_PLATFORM_WINDOWS 1
#include <windows.h>
#elif defined(__unix__) || defined(__APPLE__) || defined(__linux__)
#define DYNLOAD_PLATFORM_POSIX 1
#include <dlfcn.h>
#endif

typedef struct {
    int used;
    int registered;
    void* handle;
    DynLoadPlugin plugin; /* copy; descriptor points into library */
    char name[NODE_BUS_NAME_MAX];
    char path[DYNLOAD_PATH_MAX];
} DynLoadEntry;

static DynLoadEntry g_entries[DYNLOAD_MAX_PLUGINS];
static DynLoadStats g_stats;

static const DynLoadHostApi g_host_api = {
    (uint32_t)sizeof(DynLoadHostApi),
    DYNLOAD_ABI_MAJOR,
    DYNLOAD_ABI_MINOR,
    node_bus_publish
};

static void record(int result, const char* path, const char* name) {
    g_stats.last_result = result;
    if (path != NULL) {
        size_t len = strlen(path);
        if (len >= sizeof(g_stats.last_path)) {
            len = sizeof(g_stats.last_path) - 1;
        }
        memcpy(g_stats.last_path, path, len);
        g_stats.last_path[len] = '\0';
    }
    if (name != NULL) {
        size_t len = strlen(name);
        if (len >= sizeof(g_stats.last_name)) {
            len = sizeof(g_stats.last_name) - 1;
        }
        memcpy(g_stats.last_name, name, len);
        g_stats.last_name[len] = '\0';
    }
}

static void* platform_open(const char* path) {
#if defined(DYNLOAD_PLATFORM_WINDOWS)
    return (void*)LoadLibraryA(path);
#elif defined(DYNLOAD_PLATFORM_POSIX)
    return dlopen(path, RTLD_NOW | RTLD_LOCAL);
#else
    (void)path;
    return NULL;
#endif
}

static DynLoadEntryFn platform_entry(void* handle) {
#if defined(DYNLOAD_PLATFORM_WINDOWS)
    FARPROC proc = GetProcAddress((HMODULE)handle, DYNLOAD_ENTRY_SYMBOL);
    DynLoadEntryFn fn = NULL;
    /* FARPROC to function pointer: the documented Win32 idiom. */
    memcpy(&fn, &proc, sizeof(fn));
    return fn;
#elif defined(DYNLOAD_PLATFORM_POSIX)
    void* sym = dlsym(handle, DYNLOAD_ENTRY_SYMBOL);
    DynLoadEntryFn fn = NULL;
    memcpy(&fn, &sym, sizeof(fn));
    return fn;
#else
    (void)handle;
    return NULL;
#endif
}

static int platform_close(void* handle) {
#if defined(DYNLOAD_PLATFORM_WINDOWS)
    return FreeLibrary((HMODULE)handle) ? 0 : -1;
#elif defined(DYNLOAD_PLATFORM_POSIX)
    return dlclose(handle) == 0 ? 0 : -1;
#else
    (void)handle;
    return -1;
#endif
}

int dynload_supported(void) {
#if defined(DYNLOAD_PLATFORM_WINDOWS) || defined(DYNLOAD_PLATFORM_POSIX)
    return 1;
#else
    return 0;
#endif
}

int dynload_init(void) {
    int i;
    for (i = 0; i < DYNLOAD_MAX_PLUGINS; i++) {
        if (g_entries[i].used) {
            return DYNLOAD_ERR_INVALID;
        }
    }
    memset(g_entries, 0, sizeof(g_entries));
    memset(&g_stats, 0, sizeof(g_stats));
    return DYNLOAD_OK;
}

static int path_valid(const char* path) {
    size_t len;
    size_t i;
    int has_dir = 0;
    if (path == NULL) {
        return 0;
    }
    len = strlen(path);
    if (len == 0 || len >= DYNLOAD_PATH_MAX) {
        return 0;
    }
    for (i = 0; i < len; i++) {
        unsigned char c = (unsigned char)path[i];
        if (c < 0x20 || c == 0x7F) {
            return 0;
        }
        if (c == '/' || c == '\\') {
            has_dir = 1;
        }
    }
    /* A directory component is required: a bare filename would
     * consult the platform loader search path, which this layer
     * never does implicitly. "./plugin.so" is explicit. */
    return has_dir;
}

static DynLoadEntry* find_by_name(const char* name) {
    int i;
    if (name == NULL) {
        return NULL;
    }
    for (i = 0; i < DYNLOAD_MAX_PLUGINS; i++) {
        if (g_entries[i].used && strcmp(g_entries[i].name, name) == 0) {
            return &g_entries[i];
        }
    }
    return NULL;
}

static void fill_info(const DynLoadEntry* entry, DynLoadPluginInfo* info) {
    memset(info, 0, sizeof(*info));
    safe_strcpy(info->name, entry->name, sizeof(info->name));
    safe_strcpy(info->path, entry->path, sizeof(info->path));
    info->abi_major = entry->plugin.abi_major;
    info->abi_minor = entry->plugin.abi_minor;
    info->registered = entry->registered;
}

int dynload_load(const char* path, DynLoadPluginInfo* info) {
    DynLoadEntry* slot = NULL;
    void* handle;
    DynLoadEntryFn entry_fn;
    const DynLoadPlugin* plugin;
    int i;
    int rc;

    g_stats.load_attempts++;
    if (!dynload_supported()) {
        g_stats.load_failures++;
        record(DYNLOAD_ERR_UNSUPPORTED, path, NULL);
        return DYNLOAD_ERR_UNSUPPORTED;
    }
    if (!path_valid(path)) {
        g_stats.load_failures++;
        record(DYNLOAD_ERR_INVALID, path, NULL);
        return DYNLOAD_ERR_INVALID;
    }
    for (i = 0; i < DYNLOAD_MAX_PLUGINS; i++) {
        if (g_entries[i].used && strcmp(g_entries[i].path, path) == 0) {
            g_stats.load_failures++;
            record(DYNLOAD_ERR_DUPLICATE, path, g_entries[i].name);
            return DYNLOAD_ERR_DUPLICATE;
        }
        if (!g_entries[i].used && slot == NULL) {
            slot = &g_entries[i];
        }
    }
    if (slot == NULL) {
        g_stats.load_failures++;
        record(DYNLOAD_ERR_FULL, path, NULL);
        return DYNLOAD_ERR_FULL;
    }

    handle = platform_open(path);
    if (handle == NULL) {
        g_stats.load_failures++;
        record(DYNLOAD_ERR_OPEN, path, NULL);
        return DYNLOAD_ERR_OPEN;
    }
    entry_fn = platform_entry(handle);
    plugin = entry_fn != NULL ? entry_fn() : NULL;
    if (plugin == NULL) {
        (void)platform_close(handle);
        g_stats.load_failures++;
        record(DYNLOAD_ERR_ENTRY, path, NULL);
        return DYNLOAD_ERR_ENTRY;
    }
    if (plugin->struct_size < sizeof(DynLoadPlugin) ||
        plugin->abi_major != DYNLOAD_ABI_MAJOR ||
        plugin->descriptor == NULL ||
        plugin->descriptor->name == NULL ||
        plugin->descriptor->transport != NODE_BUS_TRANSPORT_IN_PROCESS) {
        (void)platform_close(handle);
        g_stats.load_failures++;
        record(DYNLOAD_ERR_ABI, path, NULL);
        return DYNLOAD_ERR_ABI;
    }
    if (find_by_name(plugin->descriptor->name) != NULL) {
        (void)platform_close(handle);
        g_stats.load_failures++;
        record(DYNLOAD_ERR_DUPLICATE, path, plugin->descriptor->name);
        return DYNLOAD_ERR_DUPLICATE;
    }
    if (plugin->init != NULL && plugin->init(&g_host_api) != 0) {
        (void)platform_close(handle);
        g_stats.load_failures++;
        record(DYNLOAD_ERR_INIT, path, plugin->descriptor->name);
        return DYNLOAD_ERR_INIT;
    }
    rc = node_bus_register(plugin->descriptor);
    if (rc != NODE_BUS_OK) {
        g_stats.last_node_bus_result = rc;
        if (plugin->shutdown != NULL) {
            plugin->shutdown();
        }
        (void)platform_close(handle);
        g_stats.load_failures++;
        record(DYNLOAD_ERR_REGISTER, path, plugin->descriptor->name);
        return DYNLOAD_ERR_REGISTER;
    }

    memset(slot, 0, sizeof(*slot));
    slot->used = 1;
    slot->registered = 1;
    slot->handle = handle;
    slot->plugin = *plugin;
    safe_strcpy(slot->path, path, sizeof(slot->path));
    {
        size_t len = strlen(plugin->descriptor->name);
        if (len >= sizeof(slot->name)) {
            len = sizeof(slot->name) - 1;
        }
        memcpy(slot->name, plugin->descriptor->name, len);
        slot->name[len] = '\0';
    }
    g_stats.loads++;
    record(DYNLOAD_OK, path, slot->name);
    if (info != NULL) {
        fill_info(slot, info);
    }
    return DYNLOAD_OK;
}

int dynload_unload(const char* name) {
    DynLoadEntry* entry = find_by_name(name);
    if (entry == NULL) {
        g_stats.unload_failures++;
        record(DYNLOAD_ERR_NOT_FOUND, NULL, name);
        return DYNLOAD_ERR_NOT_FOUND;
    }
    if (entry->registered) {
        int rc = node_bus_unregister(entry->name);
        if (rc != NODE_BUS_OK) {
            /* Keep the library mapped: a handler may still be
             * reachable through the bus. */
            g_stats.last_node_bus_result = rc;
            g_stats.unload_failures++;
            record(DYNLOAD_ERR_REGISTER, entry->path, entry->name);
            return DYNLOAD_ERR_REGISTER;
        }
        entry->registered = 0;
        if (entry->plugin.shutdown != NULL) {
            entry->plugin.shutdown();
        }
    }
    if (platform_close(entry->handle) != 0) {
        /* Node is off the bus and shutdown ran; retain the entry
         * so a later unload retries only the close. */
        g_stats.unload_failures++;
        record(DYNLOAD_ERR_CLOSE, entry->path, entry->name);
        return DYNLOAD_ERR_CLOSE;
    }
    record(DYNLOAD_OK, entry->path, entry->name);
    memset(entry, 0, sizeof(*entry));
    g_stats.unloads++;
    return DYNLOAD_OK;
}

int dynload_count(void) {
    int i;
    int count = 0;
    for (i = 0; i < DYNLOAD_MAX_PLUGINS; i++) {
        if (g_entries[i].used) {
            count++;
        }
    }
    return count;
}

int dynload_discover(int index, DynLoadPluginInfo* info) {
    int i;
    if (index < 0 || info == NULL) {
        return DYNLOAD_ERR_INVALID;
    }
    for (i = 0; i < DYNLOAD_MAX_PLUGINS; i++) {
        if (g_entries[i].used) {
            if (index == 0) {
                fill_info(&g_entries[i], info);
                return DYNLOAD_OK;
            }
            index--;
        }
    }
    return DYNLOAD_ERR_NOT_FOUND;
}

int dynload_find(const char* name, DynLoadPluginInfo* info) {
    DynLoadEntry* entry;
    if (info == NULL) {
        return DYNLOAD_ERR_INVALID;
    }
    entry = find_by_name(name);
    if (entry == NULL) {
        return DYNLOAD_ERR_NOT_FOUND;
    }
    fill_info(entry, info);
    return DYNLOAD_OK;
}

const DynLoadStats* dynload_stats(void) {
    return &g_stats;
}
