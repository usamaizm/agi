#include "api.h"

#include <string.h>

static APIState api_state = {0};

static int api_padded(const char* field, size_t size) {
    size_t i = 0;
    while (i < size && field[i] != '\0') i++;
    if (i == size || i == 0) return 0;
    for (i++; i < size; i++) {
        if (field[i] != '\0') return 0;
    }
    return 1;
}

static int api_method_valid(APIMethod method) {
    return method >= API_METHOD_GET && method <= API_METHOD_PATCH;
}

void api_init(void* state) {
    APIState* a = (APIState*)state;
    if (!a) return;
    memset(a, 0, sizeof(APIState));
}

void api_run(void* state) {
    /* Ticking calls nothing. */
    (void)state;
}

void api_cleanup(void* state) {
    api_init(state);
}

int api_register_endpoint(APIState* a, const char* endpoint, APIMethod method) {
    if (!a || !endpoint || !endpoint[0] || strlen(endpoint) >= 64 ||
        !api_method_valid(method) ||
        a->endpoint_count < 0 ||
        a->endpoint_count >= API_MAX_ENDPOINTS) {
        return -1; /* never truncates into a collision */
    }
    for (int i = 0; i < a->endpoint_count; i++) {
        if (strcmp(a->registered_endpoints[i], endpoint) == 0) {
            return -1; /* duplicate */
        }
    }
    memset(a->registered_endpoints[a->endpoint_count], 0, 64);
    memcpy(a->registered_endpoints[a->endpoint_count], endpoint,
           strlen(endpoint) + 1);
    a->endpoint_count++;
    return 0;
}

int api_call(APIState* a, const char* endpoint, APIMethod method, APIParameter* params, int param_count, char* response) {
    (void)response;
    if (!a || !endpoint || !endpoint[0] ||
        !api_method_valid(method) || param_count < 0 ||
        (param_count > 0 && !params)) {
        return -1;
    }
    /* No API transport exists: refuse rather than counting
     * a request and returning an empty success. */
    return -1;
}

const char* api_get_response(APIState* a) {
    /* No response is ever stored. */
    (void)a;
    return NULL;
}

int api_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(APIReportMsg)) {
        return -1;
    }
    APIReportMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    if (!api_padded(payload.endpoint, sizeof(payload.endpoint)) ||
        !api_method_valid((APIMethod)payload.method) ||
        payload.request_count < 0 || payload.last_request < 0 ||
        (payload.request_count == 0) != (payload.last_request == 0) ||
        api_state.endpoint_count < 0 ||
        api_state.endpoint_count >= API_MAX_ENDPOINTS) {
        return -1;
    }
    for (int i = 0; i < api_state.endpoint_count; i++) {
        if (strcmp(api_state.registered_endpoints[i],
                   payload.endpoint) == 0) {
            return -1; /* duplicate */
        }
    }
    memcpy(api_state.registered_endpoints[api_state.endpoint_count],
           payload.endpoint, sizeof(payload.endpoint));
    api_state.endpoint_count++;
    api_state.request_count = payload.request_count;
    api_state.last_request = (time_t)payload.last_request;
    return 0;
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
