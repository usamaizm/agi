#ifndef TCP_H
#define TCP_H

#include "module.h"
#include <stddef.h>

#define TCP_ERR_UNSUPPORTED (-2) /* No TCP transport is implemented. */
#define TCP_MAX_CONNECTIONS 16
#define TCP_MAX_WINDOW 65536

typedef enum {
    TCP_STATE_CLOSED,
    TCP_STATE_LISTEN,
    TCP_STATE_SYN_SENT,
    TCP_STATE_SYN_RECEIVED,
    TCP_STATE_ESTABLISHED,
    TCP_STATE_FIN_WAIT,
    TCP_STATE_CLOSE_WAIT,
    TCP_STATE_CLOSING
} TCPState;

typedef struct {
    int local_port;
    int remote_port;
    char remote_ip[16];
    TCPState state;
    unsigned int sequence;
    unsigned int acknowledgment;
    int window_size;
    long last_update;
} TCPConnection;

typedef struct {
    int connection_count;
    TCPConnection connections[TCP_MAX_CONNECTIONS];
    int listen_port;
    int active_listen;
} TCPModuleState;

void tcp_init(void* state);
void tcp_run(void* state);
void tcp_cleanup(void* state);

/* TCP operations return TCP_ERR_UNSUPPORTED until a real transport exists. */
int tcp_listen(TCPModuleState* t, int port);
int tcp_connect(TCPModuleState* t, const char* ip, int port);
int tcp_accept(TCPModuleState* t);
int tcp_send(TCPModuleState* t, int connection_id, const void* data, size_t len);
int tcp_close(TCPModuleState* t, int connection_id);

TCPModuleState* tcp_module_state(void);
Module* tcp_module(void);

#endif