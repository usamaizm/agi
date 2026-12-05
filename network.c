#include "network.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

static NetworkState network_state = {0};

void network_init(void* state) {
    NetworkState* net = (NetworkState*)state;
    net->url[0] = '\0';
    net->response[0] = '\0';
    net->status_code = 0;
    net->connected = 0;
    net->header_count = 0;
}

void network_run(void* state) {
    NetworkState* net = (NetworkState*)state;
    SystemContext* ctx = agi_context();
    if (!ctx) return;

    if ((rand() % 100) < 3) {
        emit_action(ctx, 1, 0.1f, 11);
    }
    (void)net;
}

void network_cleanup(void* state) {
    NetworkState* net = (NetworkState*)state;
    if (net) {
        net->connected = 0;
    }
}

int network_fetch(NetworkState* net, const char* url) {
    if (!net || !url) return -1;
    if (strlen(url) >= MAX_URL_LENGTH) return -1;
    
    strncpy(net->url, url, MAX_URL_LENGTH - 1);
    net->url[MAX_URL_LENGTH - 1] = '\0';
    net->status_code = 200;
    strncpy(net->response, "Network placeholder response", MAX_RESPONSE_SIZE - 1);
    net->response[MAX_RESPONSE_SIZE - 1] = '\0';
    net->connected = 1;
    
    return net->status_code;
}

const char* network_get_response(NetworkState* net) {
    if (!net) return NULL;
    return net->response;
}

bool network_is_connected(NetworkState* net) {
    return net && net->connected;
}

NetworkState* network_module_state(void) {
    return &network_state;
}

Module* network_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "network", &network_state, network_init, network_run, network_cleanup);
    }
    return &m;
}
