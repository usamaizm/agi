#include "http.h"
#include "context.h"
#include <stdio.h>
#include <string.h>
#include <time.h>
#include <stdlib.h>

static HTTPState http_state = {0};

void http_init(void* state) {
    HTTPState* h = (HTTPState*)state;
    h->request_count = 0;
    h->response_count = 0;
    h->last_url[0] = '\0';
}

void http_run(void* state) {
    HTTPState* h = (HTTPState*)state;
    SystemContext* ctx = agi_context();
    if (!h || !ctx) return;
    if (h->request_count > 0 && rand() % 100 < 30) {
        h->response_count++;
        emit_action(ctx, ACTION_REWARD, 0.05f, 0);
    }
}

void http_cleanup(void* state) {
    (void)state;
}

int http_request(HTTPState* h, const char* url, HTTPMethod method, const char* body) {
    (void)method;
    (void)body;
    if (!h || !url) return -1;
    h->request_count++;
    strncpy(h->last_url, url, HTTP_MAX_URL - 1);
    h->last_url[HTTP_MAX_URL - 1] = '\0';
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