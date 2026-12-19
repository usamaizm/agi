#include "server.h"
#include <limits.h>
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

static int valid_name_text(const char* name, size_t cap) {
    size_t len = 0;
    while (len < cap && name[len]) {
        unsigned char c = (unsigned char)name[len];
        if (c <= ' ' || c == 0x7f) return 0;
        len++;
    }
    if (len == 0 || len == cap) return 0;
    for (size_t i = len + 1; i < cap; i++)
        if (name[i]) return 0;
    return 1;
}

static int valid_name_cstr(const char* name) {
    if (!name || !name[0] || strlen(name) >= 32) return 0;
    for (const char* p = name; *p; p++) {
        unsigned char c = (unsigned char)*p;
        if (c <= ' ' || c == 0x7f) return 0;
    }
    return 1;
}

int server_start(ServerModuleState* s, const char* name, int port) {
    if (!s || !valid_name_cstr(name) ||
        port < 1 || port > 65535) {
        return -1;
    }
    return SERVER_ERR_UNSUPPORTED;
}

int server_stop(ServerModuleState* s, const char* name) {
    if (!s || !valid_name_cstr(name)) return -1;
    return SERVER_ERR_UNSUPPORTED;
}

int server_restart(ServerModuleState* s, const char* name) {
    if (!s || !valid_name_cstr(name)) return -1;
    return SERVER_ERR_UNSUPPORTED;
}

int server_get_status(ServerModuleState* s, const char* name) {
    if (!s || !valid_name_cstr(name)) return SERVER_ERROR;
    return SERVER_ERR_UNSUPPORTED;
}

int server_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(ServerReportMsg)) {
        return -1;
    }
    ServerReportMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    if (!valid_name_text(payload.name, sizeof(payload.name)) ||
        payload.port < 1 || payload.port > 65535 ||
        payload.status < SERVER_STOPPED ||
        payload.status > SERVER_ERROR ||
        payload.connections < 0 ||
        payload.connections > MAX_CONNECTIONS ||
        payload.requests_handled < 0 || payload.bytes_served < 0 ||
        server_state.server_count < 0 ||
        server_state.server_count >= MAX_SERVERS ||
        server_state.total_requests < 0 ||
        payload.requests_handled >
            LONG_MAX - server_state.total_requests) {
        return -1;
    }
    for (int i = 0; i < server_state.server_count; i++) {
        if (strcmp(server_state.servers[i].name, payload.name) == 0) {
            return -1;
        }
    }
    ServerInstance* inst =
        &server_state.servers[server_state.server_count];
    memset(inst, 0, sizeof(*inst));
    memcpy(inst->name, payload.name, sizeof(payload.name));
    inst->port = payload.port;
    inst->status = (ServerStatus)payload.status;
    inst->connections = payload.connections;
    inst->requests_handled = payload.requests_handled;
    inst->bytes_served = payload.bytes_served;
    server_state.server_count++;
    server_state.total_requests += payload.requests_handled;
    return 0;
}

ServerModuleState* server_module_state(void) {
    return &server_state;
}

Module* server_get_module(void) {
    module_create(&server_mod, "server", &server_state, server_init, server_run, server_cleanup);
    return &server_mod;
}
