#ifndef BUS_H
#define BUS_H

/*
 * bus.h — system-wide messaging facade ("infinity bus").
 *
 * The bus is the stable module-facing communication API. It delegates
 * delivery to the kernel and the bounded port transport; it does not
 * create a second queue, scheduler, or event log.
 */

#include "port.h"
#include <stddef.h>
#include <stdint.h>

typedef struct {
    unsigned long sent;
    unsigned long broadcast_deliveries;
    unsigned long send_failures;
} BusStats;

/* A NULL or "system" sender denotes the kernel/system endpoint. */
int bus_send(const char* from_module, const char* to_module,
             const void* data, size_t size, MessageType type);
int bus_send_typed(const char* from_module, const char* to_module,
                   const void* data, size_t size, MessageType type,
                   uintptr_t user_data);
/* Internal local-queue primitive used by the UCIe software-fabric adapter. */
int bus_send_typed_local(const char* from_module, const char* to_module,
                         const void* data, size_t size, MessageType type,
                         uintptr_t user_data);
int bus_broadcast(const char* from_module, const void* data,
                  size_t size);
int bus_receive(const char* module, Message* message);
int bus_peek(const char* module, Message* message);
int bus_available(const char* module);
int bus_resolve_endpoint(const char* module);
const BusStats* bus_stats(void);
void bus_stats_reset(void);

#endif
