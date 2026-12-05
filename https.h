#ifndef HTTPS_H
#define HTTPS_H

#include "module.h"
#include "http.h"

#define HTTPS_MAX_CERTS 8

typedef struct {
    char issuer[128];
    char subject[128];
    char valid_until[32];
    int verified;
} HTTPSCert;

typedef struct {
    HTTPState http;
    int cert_count;
    HTTPSCert certs[HTTPS_MAX_CERTS];
    int verify_peer;
} HTTPSState;

void https_init(void* state);
void https_run(void* state);
void https_cleanup(void* state);

int https_request(HTTPSState* h, const char* url, HTTPMethod method, const char* body);
int https_get(HTTPSState* h, const char* url);
int https_post(HTTPSState* h, const char* url, const char* body);

HTTPSState* https_module_state(void);
Module* https_module(void);

#endif