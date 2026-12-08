#ifndef API_H
#define API_H

#include "module.h"
#include <time.h>

#define API_MAX_ENDPOINTS 32
#define API_MAX_PARAMS 16
#define API_MAX_RESPONSE 4096

typedef enum {
    API_METHOD_GET,
    API_METHOD_POST,
    API_METHOD_PUT,
    API_METHOD_DELETE,
    API_METHOD_PATCH
} APIMethod;

typedef struct {
    char name[64];
    char value[256];
} APIParameter;

typedef struct {
    char endpoint[64];
    APIMethod method;
    int param_count;
    APIParameter params[API_MAX_PARAMS];
    char response[API_MAX_RESPONSE];
    int response_code;
} APIRequest;

typedef struct {
    int endpoint_count;
    char registered_endpoints[API_MAX_ENDPOINTS][64];
    int request_count;
    time_t last_request;
} APIState;

void api_init(void* state);
void api_run(void* state);
void api_cleanup(void* state);

int api_register_endpoint(APIState* a, const char* endpoint, APIMethod method);
int api_call(APIState* a, const char* endpoint, APIMethod method, APIParameter* params, int param_count, char* response);
const char* api_get_response(APIState* a);

APIState* api_module_state(void);
Module* api_module(void);

#endif