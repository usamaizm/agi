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
    if (net) memset(net, 0, sizeof(*net));
}

int network_fetch(NetworkState* net, const char* url) {
    if (!net || !url || !url[0] || strlen(url) >= MAX_URL_LENGTH) return -1;
    /* Unsupported is not a state change: the declared endpoint and
     * any producer-reported fields stand exactly as recorded. */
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

static int valid_url_field(const char* url) {
    size_t len = 0;
    while (len < MAX_URL_LENGTH && url[len]) {
        unsigned char c = (unsigned char)url[len];
        if (c <= ' ' || c == 0x7f) return 0;
        len++;
    }
    if (len == 0 || len == MAX_URL_LENGTH) return 0;
    for (size_t i = len + 1; i < MAX_URL_LENGTH; i++)
        if (url[i]) return 0;
    return 1;
}

int network_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(NetworkUrlMsg)) {
        return -1;
    }
    NetworkUrlMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    if (!valid_url_field(payload.url)) return -1;
    memcpy(network_state.url, payload.url, sizeof(network_state.url));
    return 0;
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
