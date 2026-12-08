#ifndef INTERNET_H
#define INTERNET_H

#include "module.h"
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

InternetState* internet_module_state(void);
Module* internet_get_module(void);

#endif