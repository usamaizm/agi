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
    if (i) memset(i, 0, sizeof(*i));
}

static int valid_url(const char* url, size_t cap) {
    if (!url || !url[0] || strlen(url) >= cap) return 0;
    for (const char* p = url; *p; p++) {
        unsigned char c = (unsigned char)*p;
        if (c <= ' ' || c == 0x7f) return 0;
    }
    return 1;
}

int internet_request(InternetState* i, const char* url, HTTPMethod method, const char* data) {
    (void)data;
    if (!i || !valid_url(url, 128) ||
        method < HTTP_METHOD_GET || method > HTTP_METHOD_HEAD)
        return -1;
    return INTERNET_ERR_UNSUPPORTED;
}

int internet_download(InternetState* i, const char* url, const char* filename) {
    if (!i || !valid_url(url, 128) || !filename || !filename[0]) return -1;
    return INTERNET_ERR_UNSUPPORTED;
}

char* internet_get_response(InternetState* i, int index) {
    /* No transport ever fills a response; never hand back the
     * empty buffer as if it were one. */
    (void)i;
    (void)index;
    return NULL;
}

int internet_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(InternetRequestMsg)) {
        return -1;
    }
    InternetRequestMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    size_t len = 0;
    while (len < sizeof(payload.url) && payload.url[len]) len++;
    if (len == 0 || len == sizeof(payload.url)) return -1;
    for (size_t k = len + 1; k < sizeof(payload.url); k++)
        if (payload.url[k]) return -1;
    if (!valid_url(payload.url, sizeof(payload.url)) ||
        payload.method < HTTP_METHOD_GET ||
        payload.method > HTTP_METHOD_HEAD)
        return -1;
    if (internet_state.request_count < 0 ||
        internet_state.request_count >= MAX_REQUESTS)
        return -1;
    HTTPRequest* req = &internet_state.requests[internet_state.request_count++];
    memset(req, 0, sizeof(*req));
    memcpy(req->url, payload.url, len + 1);
    req->method = (HTTPMethod)payload.method;
    /* status_code/response/timestamp stay 0/empty/0: unperformed. */
    memcpy(internet_state.last_url, payload.url, len + 1);
    return 0;
}

InternetState* internet_module_state(void) {
    return &internet_state;
}

Module* internet_get_module(void) {
    module_create(&internet_mod, "internet", &internet_state, internet_init, internet_run, internet_cleanup);
    return &internet_mod;
}
