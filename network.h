#ifndef NETWORK_H
#define NETWORK_H

#include "module.h"
#include "port.h"

#define NETWORK_ERR_UNSUPPORTED (-2) /* No network transport is implemented. */
#define MAX_URL_LENGTH 256
#define MAX_RESPONSE_SIZE 4096
#define MAX_HEADERS 16

typedef struct {
    char url[MAX_URL_LENGTH];
    char response[MAX_RESPONSE_SIZE];
    int status_code;
    int connected;
    char headers[MAX_HEADERS][128];
    int header_count;
} NetworkState;

void network_init(void* state);
void network_run(void* state);
void network_cleanup(void* state);

/* Returns NETWORK_ERR_UNSUPPORTED; this scaffold has no network transport. */
int network_fetch(NetworkState* net, const char* url);
const char* network_get_response(NetworkState* net);
bool network_is_connected(NetworkState* net);

/* Binary MSG_NOTIFY payload for network_handle_message. */
typedef struct {
    char url[MAX_URL_LENGTH]; /* zero-padded, non-empty */
} NetworkUrlMsg;

/* Real handler (dummy-handler tranche 13): MSG_NOTIFY
 * NetworkUrlMsg records the producer-declared endpoint exactly
 * and fetches nothing; connected/status/response/headers are
 * untouched. Unknown types and malformed payloads reject (-1)
 * with state untouched. */
int network_handle_message(const Message* msg);

NetworkState* network_module_state(void);
Module* network_module(void);

#endif
