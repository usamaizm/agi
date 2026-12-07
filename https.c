#include "https.h"
#include <stdio.h>
#include <string.h>
#include <time.h>

static HTTPSState https_state = {0};

void https_init(void* state) {
    HTTPSState* h = (HTTPSState*)state;
    http_init(&h->http);
    h->cert_count = 0;
    h->verify_peer = 1;
}

void https_run(void* state) {
    HTTPSState* h = (HTTPSState*)state;
    http_run(&h->http);
}

void https_cleanup(void* state) {
    HTTPSState* h = (HTTPSState*)state;
    http_cleanup(&h->http);
}

int https_request(HTTPSState* h, const char* url, HTTPMethod method, const char* body) {
    if (!h || !url) return -1;
    (void)method;
    (void)body;
    return HTTP_ERR_UNSUPPORTED;
}

int https_get(HTTPSState* h, const char* url) {
    return https_request(h, url, HTTP_METHOD_GET, NULL);
}

int https_post(HTTPSState* h, const char* url, const char* body) {
    return https_request(h, url, HTTP_METHOD_POST, body);
}

HTTPSState* https_module_state(void) {
    return &https_state;
}

Module* https_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "https", &https_state, https_init, https_run, https_cleanup);
    }
    return &m;
}