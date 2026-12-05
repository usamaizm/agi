#include "internet.h"
#include <stdio.h>
#include <string.h>
#include <time.h>
#include <stdlib.h>

static InternetState internet_state;
static Module internet_mod;

void internet_init(void* state) {
    InternetState* i = (InternetState*)state;
    i->request_count = 0;
    i->last_url[0] = '\0';
    i->connected = 0;
    i->bytes_sent = 0;
    i->bytes_received = 0;
    printf("[Internet] Initialized\n");
}

void internet_run(void* state) {
    InternetState* i = (InternetState*)state;
    if (i->connected && i->request_count > 0) {
        i->bytes_received += rand() % 1024;
    }
}

void internet_cleanup(void* state) {
    (void)state;
    printf("[Internet] Sent: %ld, Received: %ld\n", internet_state.bytes_sent, internet_state.bytes_received);
}

int internet_request(InternetState* i, const char* url, HTTPMethod method, const char* data) {
    if (!i) return -1;
    if (!data) return -1;
    if (i->request_count >= MAX_REQUESTS) return -1;
    HTTPRequest* req = &i->requests[i->request_count++];
    strncpy(req->url, url, 127);
    req->url[127] = '\0';
    req->method = method;
    req->status_code = 200;
    req->timestamp = time(NULL);
    strncpy(req->response, "OK", 255);
    req->response[255] = '\0';
    strncpy(i->last_url, url, 127);
    i->last_url[127] = '\0';
    i->connected = 1;
    i->bytes_sent += strlen(data);
    return 0;
}

int internet_download(InternetState* i, const char* url, const char* filename) {
    (void)filename;
    return internet_request(i, url, HTTP_METHOD_GET, "");
}

char* internet_get_response(InternetState* i, int index) {
    if (index < 0 || index >= i->request_count) return NULL;
    return i->requests[index].response;
}

InternetState* internet_module_state(void) {
    return &internet_state;
}

Module* internet_get_module(void) {
    module_create(&internet_mod, "internet", &internet_state, internet_init, internet_run, internet_cleanup);
    return &internet_mod;
}