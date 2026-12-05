#include "server.h"
#include <stdio.h>
#include <string.h>
#include <time.h>
#include <stdlib.h>

static ServerModuleState server_state;
static Module server_mod;

void server_init(void* state) {
    ServerModuleState* s = (ServerModuleState*)state;
    s->server_count = 0;
    s->last_started[0] = '\0';
    s->max_connections = MAX_CONNECTIONS;
    s->total_requests = 0;
    printf("[Server] Initialized\n");
}

void server_run(void* state) {
    ServerModuleState* s = (ServerModuleState*)state;
    for (int i = 0; i < s->server_count; i++) {
        if (s->servers[i].status == SERVER_RUNNING) {
            s->servers[i].requests_handled += rand() % 10;
            s->total_requests++;
        }
    }
}

void server_cleanup(void* state) {
    (void)state;
    printf("[Server] Total requests: %ld\n", server_state.total_requests);
}

int server_start(ServerModuleState* s, const char* name, int port) {
    if (s->server_count >= MAX_SERVERS) return -1;
    ServerInstance* srv = &s->servers[s->server_count++];
    strncpy(srv->name, name, 31);
    srv->name[31] = '\0';
    srv->port = port;
    srv->status = SERVER_RUNNING;
    srv->connections = 0;
    srv->requests_handled = 0;
    srv->bytes_served = 0;
    strncpy(s->last_started, name, 31);
    s->last_started[31] = '\0';
    printf("[Server] Started %s on port %d\n", name, port);
    return 0;
}

int server_stop(ServerModuleState* s, const char* name) {
    for (int i = 0; i < s->server_count; i++) {
        if (strcmp(s->servers[i].name, name) == 0) {
            s->servers[i].status = SERVER_STOPPED;
            printf("[Server] Stopped %s\n", name);
            return 0;
        }
    }
    return -1;
}

int server_restart(ServerModuleState* s, const char* name) {
    for (int i = 0; i < s->server_count; i++) {
        if (strcmp(s->servers[i].name, name) == 0) {
            s->servers[i].status = SERVER_STARTING;
            s->servers[i].status = SERVER_RUNNING;
            printf("[Server] Restarted %s\n", name);
            return 0;
        }
    }
    return -1;
}

int server_get_status(ServerModuleState* s, const char* name) {
    for (int i = 0; i < s->server_count; i++) {
        if (strcmp(s->servers[i].name, name) == 0) {
            return s->servers[i].status;
        }
    }
    return SERVER_ERROR;
}

ServerModuleState* server_module_state(void) {
    return &server_state;
}

Module* server_get_module(void) {
    module_create(&server_mod, "server", &server_state, server_init, server_run, server_cleanup);
    return &server_mod;
}