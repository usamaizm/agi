#ifndef HTTP_H
#define HTTP_H

#include "module.h"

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

HTTPState* http_module_state(void);
Module* http_module(void);

#endif