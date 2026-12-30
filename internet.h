#ifndef INTERNET_H
#define INTERNET_H

#include "module.h"
#include "port.h"
#include "http.h"
#include <time.h>

#define INTERNET_ERR_UNSUPPORTED (-2) /* No Internet transport is implemented. */
#define MAX_URLS 16
#define MAX_REQUESTS 8

typedef struct {
    char url[128];
    HTTPMethod method;
    char response[256];
    int status_code;
    time_t timestamp;
} HTTPRequest;

typedef struct {
    HTTPRequest requests[MAX_REQUESTS];
    int request_count;
    char last_url[128];
    int connected;
    long bytes_sent;
    long bytes_received;
} InternetState;

void internet_init(void* state);
void internet_run(void* state);
void internet_cleanup(void* state);

/* Returns INTERNET_ERR_UNSUPPORTED until a real transport is supplied. */
int internet_request(InternetState* i, const char* url, HTTPMethod method, const char* data);
int internet_download(InternetState* i, const char* url, const char* filename);
char* internet_get_response(InternetState* i, int index);

/* Binary MSG_NOTIFY payload for internet_handle_message. */
typedef struct {
    char url[128]; /* zero-padded, non-empty */
    int method;    /* HTTPMethod, 0..HTTP_METHOD_HEAD */
} InternetRequestMsg;

/* Real handler (dummy-handler tranche 13): MSG_NOTIFY
 * InternetRequestMsg records one intended request exactly
 * (status 0, empty response, timestamp 0 = unperformed) and
 * sends nothing; connected/byte counters are untouched and a
 * full table rejects. Unknown types and malformed payloads
 * reject (-1) with state untouched. */
int internet_handle_message(const Message* msg);

InternetState* internet_module_state(void);
Module* internet_get_module(void);

#endif
