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

/* Binary MSG_NOTIFY payload for https_handle_message. */
typedef struct {
    char issuer[96];      /* zero-padded, non-empty */
    char subject[96];     /* zero-padded, non-empty */
    char valid_until[32]; /* zero-padded YYYY-MM-DD */
    int verified;         /* exactly 0 or 1, producer assertion */
} HttpsCertMsg;

/* Real handler (dummy-handler tranche 14): MSG_NOTIFY
 * HttpsCertMsg appends one producer-reported certificate
 * exactly; verification is the producer's assertion only and
 * nothing is connected or verified here. Duplicates and a
 * full table reject. Unknown types and malformed payloads
 * reject (-1) with state untouched. */
int https_handle_message(const Message* msg);

HTTPSState* https_module_state(void);
Module* https_module(void);

#endif
