#include "http.h"
#include <string.h>

static HTTPState http_state = {0};

void http_init(void* state) {
    HTTPState* h = (HTTPState*)state;
    if (!h) return;
    memset(h, 0, sizeof(*h));
}

void http_run(void* state) {
    /* No HTTP transport is implemented. */
    (void)state;
}

void http_cleanup(void* state) {
    (void)state;
}

int http_request(HTTPState* h, const char* url, HTTPMethod method, const char* body) {
    (void)method;
    (void)body;
    if (!h || !url) return -1;
    return HTTP_ERR_UNSUPPORTED;
}

int http_get(HTTPState* h, const char* url) {
    return http_request(h, url, HTTP_METHOD_GET, NULL);
}

int http_post(HTTPState* h, const char* url, const char* body) {
    return http_request(h, url, HTTP_METHOD_POST, body);
}

HTTPState* http_module_state(void) {
    return &http_state;
}

Module* http_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "http", &http_state, http_init, http_run, http_cleanup);
    }
    return &m;
}
