#include "server.h"
#include <string.h>

static ServerModuleState server_state;
static Module server_mod;

void server_init(void* state) {
    ServerModuleState* s = (ServerModuleState*)state;
    if (s) memset(s, 0, sizeof(*s));
}

void server_run(void* state) {
    /* No listening socket or request dispatcher is implemented. */
    (void)state;
}

void server_cleanup(void* state) {
    ServerModuleState* s = (ServerModuleState*)state;
    if (s) memset(s, 0, sizeof(*s));
}

int server_start(ServerModuleState* s, const char* name, int port) {
    if (!s || !name || port <= 0) return -1;
    return SERVER_ERR_UNSUPPORTED;
}

int server_stop(ServerModuleState* s, const char* name) {
    (void)name;
    if (!s) return -1;
    return SERVER_ERR_UNSUPPORTED;
}

int server_restart(ServerModuleState* s, const char* name) {
    (void)name;
    if (!s) return -1;
    return SERVER_ERR_UNSUPPORTED;
}

int server_get_status(ServerModuleState* s, const char* name) {
    (void)name;
    if (!s) return SERVER_ERROR;
    return SERVER_ERR_UNSUPPORTED;
}

ServerModuleState* server_module_state(void) {
    return &server_state;
}

Module* server_get_module(void) {
    module_create(&server_mod, "server", &server_state, server_init, server_run, server_cleanup);
    return &server_mod;
}
