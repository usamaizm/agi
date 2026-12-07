#ifndef KERNEL_H
#define KERNEL_H

/*
 * kernel.h — module registry, asynchronous mailboxes, dispatch and supervision.
 *
 * Messages are posted to bounded per-module mailboxes and wake the reactor.
 * Modules may opt into event-driven activation: their autonomous callback
 * runs only after mailbox traffic or an explicit kernel_wake_module().
 * Legacy modules retain the compatibility sweep until they are migrated.
 */

#include "port.h"
#include "module.h"

#define KERNEL_MODULE_EVENT_DRIVEN 0x01u

typedef struct {
    int self_port;
    int (*handle_message)(const Message* msg);
    void (*run_autonomous)(void*);
    void* state;
    unsigned int flags;
} KernelModule;

typedef struct {
    long total_messages;
    long total_wakeups;
    long modules_woken;
    long idle_cycles;
    long total_execution_us;
    long tick_count;
    long router_allowed;
    long router_undeclared;
    long router_denied;
} KernelStats;

int kernel_init(void);
int kernel_register_module(const char* name, KernelModule* mod);
/* Unregister only while the event loop is quiescent; callers must stop/join dispatch first. */
int kernel_unregister_module(const char* name);
int kernel_send(int from_port, const char* to_module, const void* data, size_t size, MessageType type);
int kernel_send_typed(int from_port, const char* to_module, const void* data, size_t size, MessageType type, uintptr_t user_data);
int kernel_broadcast(int from_port, const void* data, size_t size);
/* Queue a non-blocking wake token. The target's handler is not called for
 * this token; its run_autonomous callback is activated by the reactor. */
int kernel_wake_module(const char* module_name);
/* Change activation policy for an already registered module. */
int kernel_set_module_flags(const char* module_name, unsigned int flags);

int kernel_poll_once(long timeout_ms);
void kernel_run(void);

int kernel_get_port(const char* module_name);
long kernel_get_tick(void);
void kernel_set_module_state(const char* name, void* state);
int kernel_set_module_handler(const char* name, int (*handler)(const Message* msg));
int kernel_module_count(void);
const char* kernel_module_name(int index);

const KernelStats* kernel_get_stats(void);
void kernel_request_shutdown(void);
int kernel_shutdown_requested(void);
void kernel_shutdown(void);

#endif
