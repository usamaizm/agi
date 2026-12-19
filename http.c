#include "http.h"
#include <limits.h>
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

static int valid_url_text(const char* url, size_t cap) {
    size_t len = 0;
    while (len < cap && url[len]) {
        unsigned char c = (unsigned char)url[len];
        if (c <= ' ' || c == 0x7f) return 0;
        len++;
    }
    if (len == 0 || len == cap) return 0;
    for (size_t i = len + 1; i < cap; i++)
        if (url[i]) return 0;
    return 1;
}

int http_request(HTTPState* h, const char* url, HTTPMethod method, const char* body) {
    (void)body;
    if (!h || !url || method < HTTP_METHOD_GET ||
        method > HTTP_METHOD_HEAD || !url[0] ||
        strlen(url) >= HTTP_MAX_URL) return -1;
    for (const char* p = url; *p; p++) {
        unsigned char c = (unsigned char)*p;
        if (c <= ' ' || c == 0x7f) return -1;
    }
    /* Unsupported is not a state change. */
    return HTTP_ERR_UNSUPPORTED;
}

int http_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(HttpRequestMsg)) {
        return -1;
    }
    HttpRequestMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    if (payload.method < HTTP_METHOD_GET ||
        payload.method > HTTP_METHOD_HEAD ||
        !valid_url_text(payload.url, sizeof(payload.url)) ||
        http_state.request_count < 0 ||
        http_state.request_count == INT_MAX) {
        return -1;
    }
    memset(http_state.last_url, 0, sizeof(http_state.last_url));
    memcpy(http_state.last_url, payload.url, sizeof(payload.url));
    http_state.request_count++;
    return 0;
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
