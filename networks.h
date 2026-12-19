#ifndef NETWORKS_H
#define NETWORKS_H

#include "module.h"
#include "port.h"

#define NETWORKS_ERR_UNSUPPORTED (-2) /* No network discovery/transport is implemented. */
#define MAX_NETWORK_ENTRIES 16
#define NETWORK_NAME_MAX 32

typedef struct {
    char name[NETWORK_NAME_MAX];
    int type;
    int status;
    long bytes_transferred;
    int connected;
} NetworkEntry;

typedef struct {
    NetworkEntry network_entries[MAX_NETWORK_ENTRIES];
    int entry_count;
    int active_count;
    long last_scan;
} NetworksState;

void networks_init(void* state);
void networks_run(void* state);
void networks_cleanup(void* state);

int networks_add(NetworksState* ns, const char* name, int type);
int networks_remove(NetworksState* ns, const char* name);
int networks_connect(NetworksState* ns, const char* name);
int networks_disconnect(NetworksState* ns, const char* name);
int networks_send(NetworksState* ns, const char* name, const void* data, int size);
int networks_get_status(NetworksState* ns, const char* name);
/* Returns NETWORKS_ERR_UNSUPPORTED; no discovery backend is available. */
int networks_scan_all(NetworksState* ns);

/* Binary MSG_NOTIFY payload for networks_handle_message. */
typedef struct {
    char name[NETWORK_NAME_MAX]; /* zero-padded, non-empty */
    int type;                    /* producer-declared, >= 0 */
} NetworksProfileMsg;

/* Real handler (dummy-handler tranche 13): MSG_NOTIFY
 * NetworksProfileMsg appends one local profile exactly and
 * connects to nothing; duplicates and a full table reject.
 * Unknown types and malformed payloads reject (-1) with state
 * untouched. */
int networks_handle_message(const Message* msg);

NetworksState* networks_module_state(void);
Module* networks_module(void);

#endif
