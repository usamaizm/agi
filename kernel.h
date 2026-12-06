#ifndef KERNEL_H
#define KERNEL_H

/*
 * kernel.h — module registry, message dispatch, supervision stats.
 *
 * The kernel owns the module table (one port per module), drains
 * ports into handle_message callbacks each poll, sweeps
 * run_autonomous callbacks, and consults the router on every send
 * via the port send hook. kernel_poll_once is the unit of work;
 * reactor_loop (reactor.c) drives it event-driven in default mode.
 * See SYSTEM_MAP.md and docs/PROTOCOLS.md.
 */

#include "port.h"
#include "module.h"

typedef struct {
    int self_port;
    int (*handle_message)(const Message* msg);
    void (*run_autonomous)(void*);
    void* state;
} KernelModule;

typedef struct {
    long total_messages;
    long total_wakeups;
    long modules_woken;
    long idle_cycles;
    long total_execution_us;
    long tick_count;
    /* Router verdicts on kernel_send (NERVOUS_SYSTEM.md §4.6):
     * allowed = a rule permits; undeclared = no rule (delivered,
     * counted); denied = an explicit deny rule (delivered and
     * logged during migration, counted). */
    long router_allowed;
    long router_undeclared;
    long router_denied;
} KernelStats;

int kernel_init(void);
int kernel_register_module(const char* name, KernelModule* mod);
/* Unregister only while the event loop is quiescent; callers must stop/join dispatch first. */
int kernel_unregister_module(const char* name);
int kernel_send(int from_port, const char* to_module, const void* data, size_t size, MessageType type);
/* kernel_send with a user_data word (request/response correlation
 * ids ride here — see docs/PROTOCOLS.md). */
int kernel_send_typed(int from_port, const char* to_module, const void* data, size_t size, MessageType type, uintptr_t user_data);
int kernel_broadcast(int from_port, const void* data, size_t size);

int kernel_poll_once(long timeout_ms);
void kernel_run(void);

int kernel_get_port(const char* module_name);
long kernel_get_tick(void);
void kernel_set_module_state(const char* name, void* state);
/* Replace a registered module's message handler (default: the
 * registry's dummy_handler). Returns 0 on success, -1 if the module
 * is not registered. */
int kernel_set_module_handler(const char* name, int (*handler)(const Message* msg));
int kernel_module_count(void);
const char* kernel_module_name(int index);

const KernelStats* kernel_get_stats(void);
void kernel_request_shutdown(void);
int kernel_shutdown_requested(void);
void kernel_shutdown(void);

#endif
