#include "network.h"
#include <string.h>

static NetworkState network_state = {0};

void network_init(void* state) {
    NetworkState* net = (NetworkState*)state;
    if (!net) return;
    memset(net, 0, sizeof(*net));
}

void network_run(void* state) {
    /* No transport is implemented. Do not fabricate connection activity. */
    (void)state;
}

void network_cleanup(void* state) {
    NetworkState* net = (NetworkState*)state;
    if (net) {
        net->connected = 0;
        net->status_code = 0;
        net->response[0] = '\0';
    }
}

int network_fetch(NetworkState* net, const char* url) {
    if (!net || !url) return -1;
    net->connected = 0;
    net->status_code = 0;
    net->response[0] = '\0';
    net->url[0] = '\0';
    return NETWORK_ERR_UNSUPPORTED;
}

const char* network_get_response(NetworkState* net) {
    (void)net;
    return NULL;
}

bool network_is_connected(NetworkState* net) {
    (void)net;
    return false;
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
