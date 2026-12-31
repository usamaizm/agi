#ifndef TCP_H
#define TCP_H

#include "module.h"
#include "port.h"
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

/* Binary MSG_NOTIFY payload for tcp_handle_message. */
typedef struct {
    int local_port;          /* 1..65535 */
    int remote_port;         /* 0..65535, 0 = unreported */
    char remote_ip[16];      /* zero-padded dotted quad, or empty
                                only when CLOSED/LISTEN */
    int state;               /* TCPState, 0..TCP_STATE_CLOSING */
    unsigned int sequence;
    unsigned int acknowledgment;
    int window_size;         /* 0..TCP_MAX_WINDOW */
    long last_update;        /* producer timestamp, >= 0 */
} TcpConnectionMsg;

/* Real handler (dummy-handler tranche 14): MSG_NOTIFY
 * TcpConnectionMsg appends one producer-reported connection
 * exactly and opens nothing; listen_port/active_listen are
 * untouched. Duplicates and a full table reject. Unknown
 * types and malformed payloads reject (-1) with state
 * untouched. */
int tcp_handle_message(const Message* msg);

TCPModuleState* tcp_module_state(void);
Module* tcp_module(void);

#endif
