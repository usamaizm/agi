#ifndef KERNEL_H
#define KERNEL_H

/*
 * kernel.h — event-driven module registry and mailbox dispatch.
 *
 * Modules execute only in response to mailbox events or explicit wakes.
 * The reactor blocks on the shared port fabric until work or a timer
 * deadline exists; there is no periodic module sweep or system tick.
 */

#include "port.h"
#include "module.h"

typedef struct {
    int self_port;
    int (*handle_message)(const Message* msg);
    void (*run_autonomous)(void*);
    void* state;
    int priority; /* base priority used by adaptive event arbitration */
} KernelModule;

typedef struct {
    long total_messages;
    long total_wakeups;
    long modules_woken;
    long idle_cycles;
    long total_execution_us;
    long uptime_ms;
    long router_allowed;
    long router_undeclared;
    long router_denied;
} KernelStats;

int kernel_init(void);
int kernel_register_module(const char* name, KernelModule* mod);
/* Unregister only while the reactor is quiescent. */
int kernel_unregister_module(const char* name);
int kernel_send(int from_port, const char* to_module, const void* data, size_t size, MessageType type);
int kernel_send_typed(int from_port, const char* to_module, const void* data, size_t size, MessageType type, uintptr_t user_data);
int kernel_broadcast(int from_port, const void* data, size_t size);
/* Queue a non-blocking wake token. It activates run_autonomous without a domain message. */
int kernel_wake_module(const char* module_name);

int kernel_poll_once(long timeout_ms);
void kernel_run(void);

int kernel_get_port(const char* module_name);
void kernel_set_module_state(const char* name, void* state);
int kernel_set_module_handler(const char* name, int (*handler)(const Message* msg));
int kernel_module_count(void);
const char* kernel_module_name(int index);

const KernelStats* kernel_get_stats(void);
void kernel_request_shutdown(void);
int kernel_shutdown_requested(void);
void kernel_shutdown(void);

#endif
