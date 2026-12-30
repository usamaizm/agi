#ifndef SOCKET_H
#define SOCKET_H

#include "module.h"
#include "port.h"

#define SOCKET_ERR_UNSUPPORTED (-2) /* No OS socket adapter is implemented. */
#define SOCKET_MAX_FD 32

typedef enum {
    SOCKET_TYPE_STREAM,
    SOCKET_TYPE_DGRAM,
    SOCKET_TYPE_RAW
} SocketType;

typedef enum {
    SOCKET_DOMAIN_INET,
    SOCKET_DOMAIN_INET6,
    SOCKET_DOMAIN_UNIX
} SocketDomain;

typedef struct {
    int fd;
    SocketType type;
    SocketDomain domain;
    int bound;
    int connected;
} Socket;

typedef struct {
    int socket_count;
    Socket sockets[SOCKET_MAX_FD];
    int max_fd;
} SocketState;

void socket_init(void* state);
void socket_run(void* state);
void socket_cleanup(void* state);

/* Socket operations return SOCKET_ERR_UNSUPPORTED until an OS adapter exists. */
int socket_create(SocketState* s, SocketDomain domain, SocketType type);
int socket_bind(SocketState* s, int fd, const char* ip, int port);
int socket_listen(SocketState* s, int fd, int backlog);
int socket_connect(SocketState* s, int fd, const char* ip, int port);
int socket_accept(SocketState* s, int fd);
int socket_close(SocketState* s, int fd);

/* Binary MSG_NOTIFY payload for socket_handle_message. */
typedef struct {
    int fd;        /* producer-reported descriptor, >= 0 */
    int type;      /* SocketType, 0..SOCKET_TYPE_RAW */
    int domain;    /* SocketDomain, 0..SOCKET_DOMAIN_UNIX */
    int bound;     /* exactly 0 or 1 */
    int connected; /* exactly 0 or 1 */
} SocketReportMsg;

/* Real handler (dummy-handler tranche 14): MSG_NOTIFY
 * SocketReportMsg appends one producer-reported socket
 * exactly and creates nothing; max_fd is the exact maximum
 * reported. Duplicates and a full table reject. Unknown
 * types and malformed payloads reject (-1) with state
 * untouched. */
int socket_handle_message(const Message* msg);

SocketState* socket_module_state(void);
Module* socket_module(void);

#endif
