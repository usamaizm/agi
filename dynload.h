#ifndef DYNLOAD_H
#define DYNLOAD_H

/*
 * dynload.h — dynamic loading of plug-and-play node modules.
 *
 * node_bus (#251) lets an unknown module join by descriptor, but
 * its code had to be linked into the process. This layer closes
 * that gap: a shared library (.so/.dll) that exports the versioned
 * entry point below is opened at runtime, its descriptor is
 * validated, and the node registers on the bus exactly like a
 * linked-in node — discovery, arbitration, route learning, and
 * fail-closed admission are the bus's, unchanged. Unloading
 * unregisters the node first, then runs the plugin's shutdown,
 * then closes the library, so no handler pointer can outlive the
 * code behind it.
 *
 * Plugin ABI (version 1): the library exports
 *     const DynLoadPlugin* agi_dynload_plugin_entry(void);
 * returning a pointer to a static DynLoadPlugin whose descriptor
 * is a NodeBusDescriptor. init (optional) runs before registration
 * and receives the host API table; shutdown (optional) runs after
 * unregistration. A plugin is in-process code by definition, so
 * its descriptor transport must be NODE_BUS_TRANSPORT_IN_PROCESS;
 * hardware transports stay behind the one legacy bridge.
 *
 * Honest limits / trust boundary:
 * - Loading a library executes its constructors and entry point
 *   with full process privileges. This is not a sandbox, not
 *   signature verification, and not authentication. The caller
 *   supplying the path is making a trust decision; there is no
 *   directory scanning, no search-path lookup (a bare filename
 *   with no directory component rejects), and no production
 *   caller yet — wiring this to a command or to RSI proposals is
 *   a later, separately gated slice.
 * - POSIX uses dlopen/dlsym/dlclose, Windows uses
 *   LoadLibraryA/GetProcAddress/FreeLibrary. Other platforms
 *   report dynload_supported() == 0 and every load fails closed.
 * - Load/unload run on the reactor thread (or while quiescent),
 *   like node_bus registration. No threads or locks are added.
 */

#include "node_bus.h"

#include <stddef.h>
#include <stdint.h>

#define DYNLOAD_ABI_MAJOR 1
#define DYNLOAD_ABI_MINOR 0
#define DYNLOAD_MAX_PLUGINS 16
#define DYNLOAD_PATH_MAX 256
#define DYNLOAD_ENTRY_SYMBOL "agi_dynload_plugin_entry"

typedef enum {
    DYNLOAD_OK = 0,
    DYNLOAD_ERR_INVALID = -1,    /* malformed path/argument */
    DYNLOAD_ERR_UNSUPPORTED = -2, /* no loader on this platform */
    DYNLOAD_ERR_OPEN = -3,       /* library could not be opened */
    DYNLOAD_ERR_ENTRY = -4,      /* entry symbol missing/null */
    DYNLOAD_ERR_ABI = -5,        /* incompatible plugin ABI */
    DYNLOAD_ERR_DUPLICATE = -6,  /* path or node name already loaded */
    DYNLOAD_ERR_INIT = -7,       /* plugin init returned failure */
    DYNLOAD_ERR_REGISTER = -8,   /* node_bus rejected the descriptor */
    DYNLOAD_ERR_NOT_FOUND = -9,  /* no such loaded plugin */
    DYNLOAD_ERR_FULL = -10,      /* plugin table full */
    DYNLOAD_ERR_CLOSE = -11      /* library close failed; entry kept */
} DynLoadResult;

/* Host services offered to a plugin at init. publish is
 * node_bus_publish: a plugin sends only IDs its descriptor
 * declared, as its own node name. The table is versioned by
 * struct_size/abi fields; plugins must check them, not assume. */
typedef struct {
    uint32_t struct_size;
    uint16_t abi_major;
    uint16_t abi_minor;
    int (*publish)(const char* sender, uint32_t id,
                   const void* data, size_t size);
} DynLoadHostApi;

/* What a plugin exports. descriptor and this struct must have
 * static storage duration inside the library; the loader keeps
 * the library mapped for exactly as long as the node is
 * registered. struct_size lets a future ABI append fields. */
typedef struct {
    uint32_t struct_size;
    uint16_t abi_major;
    uint16_t abi_minor;
    const NodeBusDescriptor* descriptor;
    int (*init)(const DynLoadHostApi* host);
    void (*shutdown)(void);
} DynLoadPlugin;

typedef const DynLoadPlugin* (*DynLoadEntryFn)(void);

/* Discovery snapshot of one loaded plugin. registered is 0 only
 * in the close-failed state: the node is off the bus but the
 * library handle is retained so unload can retry the close. */
typedef struct {
    char name[NODE_BUS_NAME_MAX];
    char path[DYNLOAD_PATH_MAX];
    uint16_t abi_major;
    uint16_t abi_minor;
    int registered;
} DynLoadPluginInfo;

typedef struct {
    unsigned long load_attempts;
    unsigned long loads;          /* currently registered loads, total */
    unsigned long load_failures;
    unsigned long unloads;
    unsigned long unload_failures;
    int last_result;              /* DynLoadResult */
    int last_node_bus_result;     /* NodeBusResult when REGISTER */
    char last_path[DYNLOAD_PATH_MAX];
    char last_name[NODE_BUS_NAME_MAX];
} DynLoadStats;

/* 1 when this build has a platform loader, else 0. */
int dynload_supported(void);

/* Reset the plugin table and stats. Fails (INVALID) while any
 * plugin is loaded: resetting would orphan mapped libraries and
 * registered handler pointers. Call after node_bus_init(). */
int dynload_init(void);

/* Open the library at path (must contain a directory component;
 * bare names reject so no loader search path is consulted),
 * resolve and validate the entry point and ABI, run init, and
 * register the descriptor on node_bus. Any failure leaves no
 * node registered, no library mapped, and the reason recorded.
 * On success info (when non-NULL) receives a snapshot. */
int dynload_load(const char* path, DynLoadPluginInfo* info);

/* Unregister the named plugin's node, run shutdown, and close
 * the library, in that order. Unknown names reject NOT_FOUND.
 * If the close itself fails the entry is kept (registered == 0)
 * and a later dynload_unload retries only the close. */
int dynload_unload(const char* name);

int dynload_count(void);
int dynload_discover(int index, DynLoadPluginInfo* info);
int dynload_find(const char* name, DynLoadPluginInfo* info);
const DynLoadStats* dynload_stats(void);

#endif
