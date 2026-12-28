#ifndef PORT_H
#define PORT_H

/*
 * port.h — in-process port queues: the one shipping transport.
 *
 * Each module owns a bounded FIFO queue; port_send copies the
 * payload in, stamps a monotonic ts_ns, and wakes waiters. Full
 * queues refuse the send and count the drop (port_dropped).
 * Message is pointer-free by design so a future transport can
 * serialize it unchanged (docs/PHY_EVALUATION.md). Payload
 * conventions per MessageType: docs/PROTOCOLS.md.
 */

#include <stddef.h>
#include <stdint.h>
#include <time.h>

#define MAX_PORTS 320
#define MAX_MESSAGE_SIZE 256
#define MAX_MESSAGES 64

typedef enum {
    MSG_NONE = 0,
    MSG_REQUEST,
    MSG_RESPONSE,
    MSG_BROADCAST,
    MSG_NOTIFY,
    MSG_ERROR,
    MSG_TIMER,
    MSG_SHUTDOWN,
    MSG_OBSERVATION /* typed sensor observation; payload is Observation (observation.h) */
} MessageType;

typedef struct {
    char data[MAX_MESSAGE_SIZE];
    size_t size;
    int from_port;
    int to_port;
    MessageType type;
    time_t timestamp; /* wall-clock seconds */
    uintptr_t user_data;
    int64_t ts_ns;    /* monotonic nanoseconds at enqueue; for latency measurement */
    int is_remote;     /* set only by the authenticated remote-ingress API */
    char remote_source[32];
    char remote_principal[64];
} Message;

typedef struct Port Port;
struct Port {
    int port_id;
    char name[32];
    Message queue[MAX_MESSAGES];
    int queue_head;
    int queue_tail;
    int message_count;
    void* wait_handle;
    int has_waiters;
    long dropped;   /* sends refused because the queue was full */
};

/* Optional policy gate invoked before enqueue on this manager
 * (outside all locks), after the destination port is validated.
 * The kernel installs its router-policy check here so every sender
 * — kernel_send and direct port_send alike — passes the same choke
 * point. Return 0 to allow the enqueue; any nonzero return vetoes
 * the send: nothing is queued, the send returns -1, and the
 * full-queue dropped counter is not touched (a policy drop is not
 * a capacity drop). remote_source is the authenticated remote
 * identity for remote-ingress sends, NULL for local sends.
 * NULL hook (default) = no gate. */
typedef int (*PortSendHook)(int from_port, int to_port, MessageType type,
                            const char* remote_source);

typedef struct {
    Port ports[MAX_PORTS];
    int port_count;
    void* global_wait_handle;
    void* manager_lock_handle;
    PortSendHook send_hook;
} PortManager;

void port_set_send_hook(PortManager* pm, PortSendHook hook);

/* Initialize manager synchronization and empty all port slots. */
void port_manager_init(PortManager* pm);
void port_manager_destroy(PortManager* pm);
/* Create a named bounded FIFO; returns its port id or -1. */
int port_create(PortManager* pm, const char* name);
/* Destroy a port and its wait handle; caller must quiesce users first. */
int port_destroy(PortManager* pm, int port);
int port_find(PortManager* pm, const char* name);
/* Enqueue a copied payload; 0 on success, -1 on invalid/full queue. */
int port_send(PortManager* pm, int from_port, int to_port, const void* data, size_t size, MessageType type);
/* Like port_send(), also preserving the opaque user_data field. */
int port_send_typed(PortManager* pm, int from_port, int to_port, const void* data, size_t size, MessageType type, uintptr_t user_data);
/* Enqueue a message after the network ingress has authenticated and authorized
 * its principal/source/target tuple. Local from_port remains -2 (remote). */
int port_send_remote_typed(PortManager* pm, int to_port, const void* data,
                           size_t size, MessageType type, uintptr_t user_data,
                           const char* remote_source,
                           const char* remote_principal);
int port_broadcast(PortManager* pm, int from_port, const void* data, size_t size, MessageType type);
/* Remove the oldest queued message; 0 on success, -1 when empty/invalid. */
int port_receive(PortManager* pm, int port, Message* msg);
/* Copy the oldest message without removing it; 0 on success, -1 otherwise. */
int port_peek(PortManager* pm, int port, Message* msg);
int port_available(PortManager* pm, int port);
long port_dropped(PortManager* pm, int port);   /* full-queue refusals; -1 if bad port */
void port_clear(PortManager* pm, int port);
/* Block until a message arrives or timeout_ms elapses; see implementation for status. */
int port_wait(PortManager* pm, int port, Message* msg, long timeout_ms);
void port_notify(PortManager* pm, int port);
PortManager* get_port_manager(void);

#endif
