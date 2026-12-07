#ifndef FABRIC_H
#define FABRIC_H

/*
 * fabric.h — topology and policy layer above the infinity bus.
 *
 * Fabric declares logical source→destination links and installs their
 * signal policy in router.c. It does not own transport buffers: all
 * payloads still travel through bus.c -> kernel.c -> port.c.
 */

#include "module.h"
#include "port.h"

#define FABRIC_MAX_LINKS 256

typedef struct {
    char source[32];
    char target[32];
    char signal_type[32];
    int active;
} FabricLink;

typedef struct {
    FabricLink links[FABRIC_MAX_LINKS];
    int link_count;
    unsigned long sends;
    unsigned long rejected_sends;
} FabricState;

void fabric_init(void* state);
int fabric_connect(FabricState* fabric, const char* source,
                   const char* target, const char* signal_type,
                   int allowed, int advisory_only);
int fabric_is_connected(FabricState* fabric, const char* source,
                        const char* target, MessageType type);
int fabric_send(FabricState* fabric, const char* source,
                const char* target, const void* data, size_t size,
                MessageType type);
int fabric_broadcast(const char* source, const void* data, size_t size);
FabricState* fabric_state(void);

#endif
