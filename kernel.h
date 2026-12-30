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
    int64_t uptime_ms;
    long router_allowed;
    long router_undeclared;
    long router_denied;
    long bus_frames_dispatched; /* via the bus dispatch hook, below */
} KernelStats;

/* Bus dispatch hook: moves up to max_frames queued bus frames into
 * receiver mailboxes (enqueue only; handlers still run through the
 * normal mailbox drain) and returns how many it dispatched, or a
 * negative value when dispatch is blocked. kernel_poll_once() calls
 * it at the start of every causal round, so frames published before
 * the poll, and frames a handler publishes while handling, are
 * delivered and handled in the same poll within the round budget.
 * This inversion keeps the kernel free of a link dependency on the
 * bus layer: node_bus installs its dispatcher here (see node_bus.h),
 * and tests that link the kernel without the bus simply never
 * install one. Install/replace/clear (NULL) only while the reactor
 * is quiescent; kernel_init() clears any installed hook. */
typedef int (*KernelBusDispatchFn)(int max_frames);
void kernel_set_bus_dispatch_hook(KernelBusDispatchFn fn);

/* Initialize the shared port fabric, routing hook, and scheduler; 0 on success. */
int kernel_init(void);
/* Register a named module and allocate its port; returns port id or -1. */
int kernel_register_module(const char* name, KernelModule* mod);
/* Replace a registered module's callbacks/state while preserving its name,
 * port, priority, and queued messages. Call only while the reactor is
 * quiescent; the priority must match and the replacement must honor the
 * existing message contract. */
int kernel_replace_module(const char* name, const KernelModule* replacement);
/* Unregister only while the reactor is quiescent. */
int kernel_unregister_module(const char* name);
/* Queue a message by destination module name; 0 on enqueue, -1 on failure. */
int kernel_send(int from_port, const char* to_module, const void* data, size_t size, MessageType type);
/* Like kernel_send(), with an opaque uintptr_t value copied into Message.user_data. */
int kernel_send_typed(int from_port, const char* to_module, const void* data, size_t size, MessageType type, uintptr_t user_data);
/* Trusted ingress only: caller must authenticate and authorize the remote
 * principal before invoking this function. The identity is retained in Message. */
int kernel_send_remote_typed(const char* remote_source,
                             const char* remote_principal,
                             const char* to_module, const void* data,
                             size_t size, MessageType type,
                             uintptr_t user_data);
/* Send to all registered ports except from_port; returns successful send count. */
int kernel_broadcast(int from_port, const void* data, size_t size);
/* Queue a non-blocking wake token. It activates run_autonomous without a domain message. */
int kernel_wake_module(const char* module_name);

/* Dispatch available work, waiting up to timeout_ms; negative means indefinite. */
int kernel_poll_once(long timeout_ms);
/* Blocking runtime wrapper; returns when shutdown is requested. */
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
