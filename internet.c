#include "internet.h"
#include <string.h>

static InternetState internet_state;
static Module internet_mod;

void internet_init(void* state) {
    InternetState* i = (InternetState*)state;
    if (i) memset(i, 0, sizeof(*i));
}

void internet_run(void* state) {
    /* No Internet transport is implemented. */
    (void)state;
}

void internet_cleanup(void* state) {
    InternetState* i = (InternetState*)state;
    if (i) {
        i->connected = 0;
        i->bytes_received = 0;
        i->bytes_sent = 0;
    }
}

int internet_request(InternetState* i, const char* url, HTTPMethod method, const char* data) {
    (void)url;
    (void)method;
    (void)data;
    if (!i) return -1;
    return INTERNET_ERR_UNSUPPORTED;
}

int internet_download(InternetState* i, const char* url, const char* filename) {
    (void)url;
    (void)filename;
    if (!i) return -1;
    return INTERNET_ERR_UNSUPPORTED;
}

char* internet_get_response(InternetState* i, int index) {
    (void)i;
    (void)index;
    return NULL;
}

InternetState* internet_module_state(void) {
    return &internet_state;
}

Module* internet_get_module(void) {
    module_create(&internet_mod, "internet", &internet_state, internet_init, internet_run, internet_cleanup);
    return &internet_mod;
}
