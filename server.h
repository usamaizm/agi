#ifndef SERVER_H
#define SERVER_H

#include "module.h"

#define SERVER_ERR_UNSUPPORTED (-2) /* No listening server is implemented. */
#define MAX_SERVERS 8
#define MAX_CONNECTIONS 16

typedef enum {
    SERVER_STOPPED,
    SERVER_STARTING,
    SERVER_RUNNING,
    SERVER_STOPPING,
    SERVER_ERROR
} ServerStatus;

typedef struct {
    char name[32];
    int port;
    ServerStatus status;
    int connections;
    long requests_handled;
    long bytes_served;
} ServerInstance;

typedef struct {
    ServerInstance servers[MAX_SERVERS];
    int server_count;
    char last_started[32];
    int max_connections;
    long total_requests;
} ServerModuleState;

void server_init(void* state);
void server_run(void* state);
void server_cleanup(void* state);

/* Server lifecycle operations return SERVER_ERR_UNSUPPORTED. */
int server_start(ServerModuleState* s, const char* name, int port);
int server_stop(ServerModuleState* s, const char* name);
int server_restart(ServerModuleState* s, const char* name);
int server_get_status(ServerModuleState* s, const char* name);

ServerModuleState* server_module_state(void);
Module* server_get_module(void);

#endif