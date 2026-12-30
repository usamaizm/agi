#ifndef HTTP_H
#define HTTP_H

#include "module.h"
#include "port.h"

#define HTTP_ERR_UNSUPPORTED (-2) /* No HTTP transport is implemented. */
#define HTTP_MAX_HEADERS 32
#define HTTP_MAX_BODY 4096
#define HTTP_MAX_URL 512

typedef enum {
    HTTP_METHOD_GET,
    HTTP_METHOD_POST,
    HTTP_METHOD_PUT,
    HTTP_METHOD_DELETE,
    HTTP_METHOD_HEAD
} HTTPMethod;

typedef struct {
    char name[64];
    char value[256];
} HTTPHeader;

typedef struct {
    HTTPMethod method;
    char url[HTTP_MAX_URL];
    char host[128];
    int status_code;
    char status_msg[64];
    int header_count;
    HTTPHeader headers[HTTP_MAX_HEADERS];
    char body[HTTP_MAX_BODY];
    int body_length;
} HTTPRequestDetail;

typedef struct {
    int request_count;
    int response_count;
    char last_url[HTTP_MAX_URL];
} HTTPState;

void http_init(void* state);
void http_run(void* state);
void http_cleanup(void* state);

/* Returns HTTP_ERR_UNSUPPORTED until a real, optional transport is supplied. */
int http_request(HTTPState* h, const char* url, HTTPMethod method, const char* body);
int http_get(HTTPState* h, const char* url);
int http_post(HTTPState* h, const char* url, const char* body);

/* Binary MSG_NOTIFY payload for http_handle_message. The URL
 * field is bounded by the message size, below HTTP_MAX_URL. */
typedef struct {
    char url[240]; /* zero-padded, non-empty */
    int method;    /* HTTPMethod, 0..HTTP_METHOD_HEAD */
} HttpRequestMsg;

/* Real handler (dummy-handler tranche 14): MSG_NOTIFY
 * HttpRequestMsg records one intended request exactly
 * (request_count and last_url) and sends nothing;
 * response_count is untouched. Unknown types and malformed
 * payloads reject (-1) with state untouched. */
int http_handle_message(const Message* msg);

HTTPState* http_module_state(void);
Module* http_module(void);

#endif
