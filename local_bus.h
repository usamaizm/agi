#ifndef LOCAL_BUS_H
#define LOCAL_BUS_H

/* Local module transport facade. UCIe software-fabric adapters use this
 * interface to reach the existing bounded in-process port queues. */
#include "error.h"
#include "port.h"
#include <stddef.h>
#include <stdint.h>

agi_status local_bus_send(const char *source, const char *target,
                          const void *payload, size_t payload_size,
                          MessageType message_type, uint64_t correlation_id);
int local_bus_receive(const char *module, Message *message);
int local_bus_peek(const char *module, Message *message);
int local_bus_available(const char *module);
int local_bus_broadcast(const char *source, const void *payload,
                        size_t payload_size, size_t *delivered);
int local_bus_resolve_endpoint(const char *module);

#endif
