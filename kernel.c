#include "kernel.h"
#include "init.h"
#include "reactor.h"
#include "router.h"
#include "logging.h"
#include <stdio.h>
#include <string.h>
#include <time.h>
#include <signal.h>

#ifdef _WIN32
#include <windows.h>
#else
#include <unistd.h>
#include <sys/time.h>
#include <pthread.h>
#endif

#define MAX_MODULES MAX_PORTS

typedef struct {
    char name[32];
    int port;
    KernelModule module;
    int active;
    unsigned int flags;
    long last_tick;
} RegisteredModule;

static RegisteredModule registered_modules[MAX_MODULES];
static int module_count = 0;
static long system_tick = 0;
static volatile sig_atomic_t shutdown_requested = 0;
static KernelStats stats = {0};

static void kernel_router_hook(int from_port, int to_port, MessageType type);

static long now_ms(void) {
#ifdef _WIN32
    LARGE_INTEGER freq, count;
    QueryPerformanceFrequency(&freq);
    QueryPerformanceCounter(&count);
    return (long)(count.QuadPart * 1000LL / freq.QuadPart);
#else
    struct timeval tv;
    gettimeofday(&tv, NULL);
    return (long)tv.tv_sec * 1000L + (long)tv.tv_usec / 1000L;
#endif
}

int kernel_init(void) {
    /* One fabric: the kernel polls the same PortManager that
     * sensors/timer/accumulators send on via get_port_manager().
     * (Previously the kernel kept a private manager and every
     * production send went to an uninitialized one — issue #12.) */
    port_manager_destroy(get_port_manager());
    port_manager_init(get_port_manager());
    if (!get_port_manager()->global_wait_handle) return -1;
    port_set_send_hook(get_port_manager(), kernel_router_hook);
    module_count = 0;
    system_tick = now_ms();
    shutdown_requested = 0;
    memset(&stats, 0, sizeof(stats));
    return 0;
}

int kernel_register_module(const char* name, KernelModule* mod) {
    if (!name || !mod || name[0] == '\0' || strlen(name) >= sizeof(registered_modules[0].name)) return -1;

    int slot = -1;
    for (int i = 0; i < module_count; ++i) {
        if (registered_modules[i].active && strcmp(registered_modules[i].name, name) == 0) return -1;
        if (slot < 0 && !registered_modules[i].active) slot = i;
    }
    if (slot < 0) {
        if (module_count >= MAX_MODULES) return -1;
        slot = module_count;
    }

    int port = port_create(get_port_manager(), name);
    if (port < 0) return -1;

    RegisteredModule* entry = &registered_modules[slot];
    strncpy(entry->name, name, sizeof(entry->name) - 1);
    entry->name[sizeof(entry->name) - 1] = '\0';
    entry->port = port;
    entry->module = *mod;
    entry->active = 1;
    entry->flags = mod->flags;
    entry->last_tick = now_ms();
    entry->module.self_port = port;

    if (slot == module_count) ++module_count;
    printf("[Kernel] Registered module '%s' on port %d\n", name, port);
    return port;
}

int kernel_unregister_module(const char* name) {
    if (!name) return -1;
    for (int i = 0; i < module_count; i++) {
        if (registered_modules[i].active && strcmp(registered_modules[i].name, name) == 0) {
            if (port_destroy(get_port_manager(), registered_modules[i].port) != 0) return -1;
            registered_modules[i].active = 0;
            printf("[Kernel] Unregistered module '%s'\n", name);
            return 0;
        }
    }
    return -1;
}

static const char* message_type_name(MessageType type) {
    switch (type) {
        case MSG_REQUEST:   return "MSG_REQUEST";
        case MSG_RESPONSE:  return "MSG_RESPONSE";
        case MSG_BROADCAST: return "MSG_BROADCAST";
        case MSG_NOTIFY:    return "MSG_NOTIFY";
        case MSG_ERROR:     return "MSG_ERROR";
        case MSG_TIMER:     return "MSG_TIMER";
        case MSG_SHUTDOWN:  return "MSG_SHUTDOWN";
        case MSG_NONE:      return "MSG_NONE";
        default:            return "MSG_UNKNOWN";
    }
}

/* Router consultation on the send path (issue #12,
 * NERVOUS_SYSTEM.md §4.6), installed as the port manager's send
 * hook so every sender — kernel_send and direct port_send alike —
 * passes the same choke point. The routing table declares intended
 * connections; a send along an undeclared connection is still
 * delivered during migration but counted, so the table converges
 * to truth. An explicit deny rule is counted and logged — also
 * still delivered for now; flipping deny to drop is a later,
 * deliberate step once the table is complete. */
static void kernel_router_hook(int from_port, int to_port, MessageType type) {
    const char* source = "system";
    const char* target = "unknown";
    PortManager* pm = get_port_manager();
    if (pm && from_port >= 0 && from_port < MAX_PORTS &&
        pm->ports[from_port].name[0] != '\0') {
        source = pm->ports[from_port].name;
    }
    if (pm && to_port >= 0 && to_port < MAX_PORTS &&
        pm->ports[to_port].name[0] != '\0') {
        target = pm->ports[to_port].name;
    }
    int verdict = router_lookup(router_module_state(), source, target,
                                message_type_name(type));
    if (verdict > 0) {
        stats.router_allowed++;
    } else if (verdict == 0) {
        stats.router_denied++;
        LOG(LOG_WARN, "router denied send %s -> %s (%s); delivered anyway during migration",
            source, target, message_type_name(type));
    } else {
        stats.router_undeclared++;
    }
}

int kernel_send(int from_port, const char* to_module, const void* data, size_t size, MessageType type) {
    return kernel_send_typed(from_port, to_module, data, size, type, 0);
}

int kernel_send_typed(int from_port, const char* to_module, const void* data, size_t size, MessageType type, uintptr_t user_data) {
    int to_port = port_find(get_port_manager(), to_module);
    if (to_port < 0) return -1;
    int result = port_send_typed(get_port_manager(), from_port, to_port, data, size, type, user_data);
    if (result == 0) {
        stats.total_messages++;
        port_notify(get_port_manager(), to_port);
    }
    return result;
}

int kernel_broadcast(int from_port, const void* data, size_t size) {
    int sent = 0;
    for (int i = 0; i < module_count; i++) {
        if (registered_modules[i].port != from_port && registered_modules[i].active) {
            if (port_send(get_port_manager(), from_port, registered_modules[i].port, data, size, MSG_BROADCAST) == 0) {
                sent++;
                port_notify(get_port_manager(), registered_modules[i].port);
            }
        }
    }
    stats.total_messages += sent;
    return sent;
}

int kernel_wake_module(const char* module_name) {
    int port = kernel_get_port(module_name);
    if (port < 0) return -1;
    /* MSG_NONE is a control token: it wakes the mailbox without
     * pretending to be domain data or invoking handle_message. */
    if (port_send(get_port_manager(), -1, port, NULL, 0, MSG_NONE) != 0) return -1;
    stats.total_messages++;
    port_notify(get_port_manager(), port);
    return 0;
}

int kernel_set_module_flags(const char* module_name, unsigned int flags) {
    if (!module_name) return -1;
    for (int i = 0; i < module_count; ++i) {
        RegisteredModule* rm = &registered_modules[i];
        if (rm->active && strcmp(rm->name, module_name) == 0) {
            rm->flags = flags;
            return 0;
        }
    }
    return -1;
}

int kernel_poll_once(long timeout_ms) {
    stats.total_wakeups++;
    long start_wait = now_ms();

    for (int i = 0; i < module_count; i++) {
        RegisteredModule* rm = &registered_modules[i];
        if (!rm->active) continue;
        int mailbox_woken = 0;
        while (port_available(get_port_manager(), rm->port) > 0) {
            Message msg;
            if (port_receive(get_port_manager(), rm->port, &msg) != 0) continue;
            mailbox_woken = 1;
            if (msg.type != MSG_NONE && rm->module.handle_message) {
                int handler_result = rm->module.handle_message(&msg);
                reactor_note_handler_result(rm->name, handler_result);
            }
        }
        if (rm->module.run_autonomous &&
            (!(rm->flags & KERNEL_MODULE_EVENT_DRIVEN) || mailbox_woken)) {
            rm->module.run_autonomous(rm->module.state);
            stats.modules_woken++;
        }
    }

    if (timeout_ms == 0) return 0;

    long remaining = -1;
    if (timeout_ms > 0) {
        long elapsed = now_ms() - start_wait;
        remaining = (elapsed >= timeout_ms) ? 0 : timeout_ms - elapsed;
    }

    stats.idle_cycles++;
    return port_wait(get_port_manager(), -1, NULL, remaining);
}

void kernel_run(void) {
    printf("[Kernel] Event loop started (bounded interruptible wait)\n");
    while (!shutdown_requested) {
        /* Signal handlers only set a flag; bounded waits let this loop observe it. */
        kernel_poll_once(250);
    }
    printf("[Kernel] Event loop stopped\n");
}

int kernel_get_port(const char* module_name) {
    return port_find(get_port_manager(), module_name);
}

long kernel_get_tick(void) {
    return now_ms() - system_tick;
}

void kernel_set_module_state(const char* name, void* state) {
    if (!name) return;
    for (int i = 0; i < module_count; i++) {
        if (registered_modules[i].active && strcmp(registered_modules[i].name, name) == 0) {
            registered_modules[i].module.state = state;
            return;
        }
    }
}

int kernel_set_module_handler(const char* name, int (*handler)(const Message* msg)) {
    if (!name || !handler) return -1;
    for (int i = 0; i < module_count; i++) {
        if (registered_modules[i].active && strcmp(registered_modules[i].name, name) == 0) {
            registered_modules[i].module.handle_message = handler;
            return 0;
        }
    }
    return -1;
}

int kernel_module_count(void) {
    int active_count = 0;
    for (int i = 0; i < module_count; ++i) {
        if (registered_modules[i].active) ++active_count;
    }
    return active_count;
}

const char* kernel_module_name(int index) {
    if (index < 0) return NULL;
    int active_index = 0;
    for (int i = 0; i < module_count; ++i) {
        if (!registered_modules[i].active) continue;
        if (active_index++ == index) return registered_modules[i].name;
    }
    return NULL;
}

const KernelStats* kernel_get_stats(void) {
    stats.tick_count = kernel_get_tick();
    return &stats;
}

void kernel_request_shutdown(void) {
    shutdown_requested = 1;
}

int kernel_shutdown_requested(void) {
    return shutdown_requested;
}

void kernel_shutdown(void) {
    kernel_request_shutdown();
    port_notify(get_port_manager(), -1);
}
