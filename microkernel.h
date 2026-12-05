#ifndef MICROKERNEL_H
#define MICROKERNEL_H

#include "port.h"
#include "module.h"

typedef struct {
    int self_port;
    int (*handle_message)(const Message* msg);
    void (*run_autonomous)(void*);
    void* state;
} MicrokernelModule;

typedef struct {
    long total_messages;
    long total_wakeups;
    long modules_woken;
    long idle_cycles;
    long total_execution_us;
    long tick_count;  // now uptime ms
} MicrokernelStats;

int microkernel_init(void);
int microkernel_register_module(const char* name, MicrokernelModule* mod);
int microkernel_unregister_module(const char* name);
int microkernel_send(int from_port, const char* to_module, const void* data, size_t size, MessageType type);
int microkernel_broadcast(int from_port, const void* data, size_t size);

int microkernel_poll_once(long timeout_ms);  // -1 = block indefinitely
void microkernel_run(void);  // runs event loop until shutdown

int microkernel_get_port(const char* module_name);
long microkernel_get_tick(void);  // returns uptime ms
void microkernel_set_module_state(const char* name, void* state);
int microkernel_module_count(void);
const char* microkernel_module_name(int index);

const MicrokernelStats* microkernel_get_stats(void);
void microkernel_shutdown(void);

#endif