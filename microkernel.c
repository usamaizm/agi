#include "microkernel.h"
#include "init.h"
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
    MicrokernelModule module;
    int active;
    long last_tick;
} RegisteredModule;

static RegisteredModule registered_modules[MAX_MODULES];
static int module_count = 0;
static PortManager port_manager;
static long system_tick = 0;
static volatile sig_atomic_t shutdown_requested = 0;
static MicrokernelStats stats = {0};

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

int microkernel_init(void) {
    port_manager_destroy(&port_manager);
    port_manager_init(&port_manager);
    if (!port_manager.global_wait_handle) return -1;
    module_count = 0;
    system_tick = now_ms();
    shutdown_requested = 0;
    memset(&stats, 0, sizeof(stats));
    return 0;
}

int microkernel_register_module(const char* name, MicrokernelModule* mod) {
    if (!name || !mod || module_count >= MAX_MODULES) return -1;
    int port = port_create(&port_manager, name);
    if (port < 0) return -1;

    strncpy(registered_modules[module_count].name, name, 31);
    registered_modules[module_count].name[31] = '\0';
    registered_modules[module_count].port = port;
    registered_modules[module_count].module = *mod;
    registered_modules[module_count].active = 1;
    registered_modules[module_count].last_tick = now_ms();
    registered_modules[module_count].module.self_port = port;

    module_count++;
    printf("[Microkernel] Registered module '%s' on port %d\n", name, port);
    return port;
}

int microkernel_unregister_module(const char* name) {
    if (!name) return -1;
    for (int i = 0; i < module_count; i++) {
        if (strcmp(registered_modules[i].name, name) == 0) {
            registered_modules[i].active = 0;
            printf("[Microkernel] Unregistered module '%s'\n", name);
            return 0;
        }
    }
    return -1;
}

int microkernel_send(int from_port, const char* to_module, const void* data, size_t size, MessageType type) {
    int to_port = port_find(&port_manager, to_module);
    if (to_port < 0) return -1;
    int result = port_send(&port_manager, from_port, to_port, data, size, type);
    if (result == 0) {
        stats.total_messages++;
        port_notify(&port_manager, to_port);
    }
    return result;
}

int microkernel_broadcast(int from_port, const void* data, size_t size) {
    int sent = 0;
    for (int i = 0; i < module_count; i++) {
        if (registered_modules[i].port != from_port && registered_modules[i].active) {
            if (port_send(&port_manager, from_port, registered_modules[i].port, data, size, MSG_BROADCAST) == 0) {
                sent++;
                port_notify(&port_manager, registered_modules[i].port);
            }
        }
    }
    stats.total_messages += sent;
    return sent;
}

int microkernel_poll_once(long timeout_ms) {
    stats.total_wakeups++;
    long start_wait = now_ms();

    for (int i = 0; i < module_count; i++) {
        RegisteredModule* rm = &registered_modules[i];
        if (!rm->active) continue;
        while (port_available(&port_manager, rm->port) > 0) {
            Message msg;
            if (port_receive(&port_manager, rm->port, &msg) == 0 && rm->module.handle_message) {
                rm->module.handle_message(&msg);
            }
        }
    }

    for (int i = 0; i < module_count; i++) {
        RegisteredModule* rm = &registered_modules[i];
        if (rm->active && rm->module.run_autonomous) {
            rm->module.run_autonomous(rm->module.state);
        }
    }

    if (timeout_ms == 0) return 0;

    long remaining = -1;
    if (timeout_ms > 0) {
        long elapsed = now_ms() - start_wait;
        remaining = (elapsed >= timeout_ms) ? 0 : timeout_ms - elapsed;
    }

    stats.idle_cycles++;
    return port_wait(&port_manager, -1, NULL, remaining);
}

void microkernel_run(void) {
    printf("[Microkernel] Event loop started (bounded interruptible wait)\n");
    while (!shutdown_requested) {
        /* Signal handlers only set a flag; bounded waits let this loop observe it. */
        microkernel_poll_once(250);
    }
    printf("[Microkernel] Event loop stopped\n");
}

int microkernel_get_port(const char* module_name) {
    return port_find(&port_manager, module_name);
}

long microkernel_get_tick(void) {
    return now_ms() - system_tick;
}

void microkernel_set_module_state(const char* name, void* state) {
    if (!name) return;
    for (int i = 0; i < module_count; i++) {
        if (strcmp(registered_modules[i].name, name) == 0) {
            registered_modules[i].module.state = state;
            return;
        }
    }
}

int microkernel_module_count(void) {
    return module_count;
}

const char* microkernel_module_name(int index) {
    if (index < 0 || index >= module_count) return NULL;
    return registered_modules[index].name;
}

const MicrokernelStats* microkernel_get_stats(void) {
    stats.tick_count = microkernel_get_tick();
    return &stats;
}

void microkernel_request_shutdown(void) {
    shutdown_requested = 1;
}

void microkernel_shutdown(void) {
    microkernel_request_shutdown();
    port_notify(&port_manager, -1);
}
