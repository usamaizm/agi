#ifndef SOCKETS_H
#define SOCKETS_H

#include "module.h"
#include "socket.h"
#include <time.h>

#define SOCKETS_MAX_MANAGED 64

typedef struct {
    SocketState base;
    int managed_count;
    int managed_fds[SOCKETS_MAX_MANAGED];
    time_t last_activity;
} SocketsState;

void sockets_init(void* state);
void sockets_run(void* state);
void sockets_cleanup(void* state);

int sockets_create(SocketsState* s, SocketDomain domain, SocketType type);
int sockets_bind(SocketsState* s, int fd, const char* ip, int port);
int sockets_listen(SocketsState* s, int fd, int backlog);
int sockets_connect(SocketsState* s, int fd, const char* ip, int port);
int sockets_accept(SocketsState* s, int fd);
int sockets_close(SocketsState* s, int fd);
int sockets_shutdown(SocketsState* s, int fd, int how);

SocketsState* sockets_module_state(void);
Module* sockets_module(void);

#endif