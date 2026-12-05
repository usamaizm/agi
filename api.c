#include "api.h"
#include "memory_safety.h"
#include <stdio.h>
#include <string.h>
#include <time.h>

static APIState api_state = {0};

void api_init(void* state) {
    APIState* a = (APIState*)state;
    a->endpoint_count = 0;
    a->request_count = 0;
    a->last_request = 0;
}

void api_run(void* state) {
    APIState* a = (APIState*)state;
    (void)a;
}

void api_cleanup(void* state) {
    (void)state;
}

int api_register_endpoint(APIState* a, const char* endpoint, APIMethod method) {
    (void)method;
    if (!a || !endpoint || a->endpoint_count >= API_MAX_ENDPOINTS) return -1;
    safe_strcpy(a->registered_endpoints[a->endpoint_count], endpoint, sizeof(a->registered_endpoints[a->endpoint_count]));
    a->endpoint_count++;
    return 0;
}

int api_call(APIState* a, const char* endpoint, APIMethod method, APIParameter* params, int param_count, char* response) {
    (void)method;
    (void)params;
    (void)param_count;
    if (!a || !endpoint) return -1;
    a->request_count++;
    a->last_request = time(NULL);
    if (response) {
        response[0] = '\0';
    }
    return 0;
}

const char* api_get_response(APIState* a) {
    (void)a;
    return NULL;
}

APIState* api_module_state(void) {
    return &api_state;
}

Module* api_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "api", &api_state, api_init, api_run, api_cleanup);
    }
    return &m;
}