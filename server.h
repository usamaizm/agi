#ifndef SERVER_H
#define SERVER_H

#include "module.h"
#include "port.h"

#define SERVER_ERR_UNSUPPORTED (-2) /* No listening server is implemented. */
#define MAX_SERVERS 8
#define MAX_CONNECTIONS 16

typedef enum {
    SERVER_STOPPED,
    SERVER_STARTING,
    SERVER_RUNNING,
    SERVER_STOPPING,
    SERVER_ERROR
} ServerStatus;

typedef struct {
    char name[32];
    int port;
    ServerStatus status;
    int connections;
    long requests_handled;
    long bytes_served;
} ServerInstance;

typedef struct {
    ServerInstance servers[MAX_SERVERS];
    int server_count;
    char last_started[32];
    int max_connections;
    long total_requests;
} ServerModuleState;

void server_init(void* state);
void server_run(void* state);
void server_cleanup(void* state);

/* Server lifecycle operations return SERVER_ERR_UNSUPPORTED. */
int server_start(ServerModuleState* s, const char* name, int port);
int server_stop(ServerModuleState* s, const char* name);
int server_restart(ServerModuleState* s, const char* name);
int server_get_status(ServerModuleState* s, const char* name);

/* Binary MSG_NOTIFY payload for server_handle_message. */
typedef struct {
    char name[32];       /* zero-padded, non-empty */
    int port;            /* 1..65535 */
    int status;          /* ServerStatus, 0..SERVER_ERROR */
    int connections;     /* 0..MAX_CONNECTIONS */
    long requests_handled; /* producer-reported, >= 0 */
    long bytes_served;     /* producer-reported, >= 0 */
} ServerReportMsg;

/* Real handler (dummy-handler tranche 14): MSG_NOTIFY
 * ServerReportMsg appends one producer-reported server
 * exactly and starts nothing; last_started and
 * max_connections are untouched and total_requests is the
 * exact sum reported. Duplicates and a full table reject.
 * Unknown types and malformed payloads reject (-1) with
 * state untouched. */
int server_handle_message(const Message* msg);

ServerModuleState* server_module_state(void);
Module* server_get_module(void);

#endif
