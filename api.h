#ifndef API_H
#define API_H

#include "module.h"
#include "port.h"
#include <stdint.h>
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

/* Register records an endpoint exactly: nonempty, never
 * truncated, duplicates reject; the method is validated
 * but not stored (the state has no method slot). Call is
 * refused (-1) with state untouched: no API transport
 * exists, so no success or response is fabricated, and
 * get_response stays NULL. */
int api_register_endpoint(APIState* a, const char* endpoint, APIMethod method);
int api_call(APIState* a, const char* endpoint, APIMethod method, APIParameter* params, int param_count, char* response);
const char* api_get_response(APIState* a);

/* Binary MSG_NOTIFY payload: one producer-reported
 * endpoint, appended exactly with the producer-reported
 * request totals recorded exactly; nothing is called by
 * message. Endpoint nonempty zero-padded, method in
 * range (validated, not stored), request_count >= 0 and
 * last_request >= 0, each zero exactly while the other
 * is. A duplicate endpoint rejects. */
typedef struct {
    char endpoint[64]; /* zero-padded */
    int32_t method;
    int32_t request_count;
    int64_t last_request;
} APIReportMsg;

/* Real handler (dummy-handler tranche 32): MSG_NOTIFY
 * APIReportMsg appends the producer-reported endpoint
 * exactly. Unknown types and malformed payloads reject
 * (-1) with state untouched. */
int api_handle_message(const Message* msg);

APIState* api_module_state(void);
Module* api_module(void);

#endif
