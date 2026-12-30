#ifndef PIPES_H
#define PIPES_H

#include "module.h"
#include "port.h"
#include <stdint.h>
#include <time.h>

#define MAX_PIPE_CONNECTIONS 16
#define PIPE_CONNECTION_BUFFER 256

typedef struct {
    char name[32];
    int source_port;
    int dest_port;
    int buffer_size;
    int current_size;    /* bytes waiting for pipes_receive */
    int active;
    char pending[PIPE_CONNECTION_BUFFER];
} PipeConnection;

typedef struct {
    PipeConnection connections[MAX_PIPE_CONNECTIONS];
    int connection_count;
    time_t last_activity; /* 0 until an accepted send/receive */
} PipesState;

void pipes_connection_init(void* state);
void pipes_connection_run(void* state);
void pipes_connection_cleanup(void* state);

/* Connect one named pipe exactly; returns 0 or -1. Empty or
 * over-long names, duplicates, negative endpoints, or a full
 * table reject with state untouched. */
int pipes_connect(PipesState* p, const char* name, int source, int dest);
int pipes_disconnect(PipesState* p, const char* name);
/* Queue one payload verbatim; returns size or -1. Oversize
 * payloads and undelivered bytes reject instead of truncating
 * or overwriting. */
int pipes_send(PipesState* p, const char* pipe_name, const void* data, int size);
/* Copy out waiting bytes; returns bytes copied or -1 when none
 * wait. A short buffer leaves the remainder pending. */
int pipes_receive(PipesState* p, const char* pipe_name, void* data, int max_size);

/* Binary MSG_NOTIFY payload for pipes_handle_message. */
typedef struct {
    char name[32];       /* nonempty, zero-padded */
    int source_port;     /* >= 0, as reported */
    int dest_port;       /* >= 0, as reported */
} PipesConnectMsg;

/* Real handler (dummy-handler tranche 11): MSG_NOTIFY
 * PipesConnectMsg connects the pipe exactly and sends nothing.
 * Unknown types and malformed payloads reject (-1) with state
 * untouched. */
#define PIPES_CMD_MAGIC 0x50495031u
typedef enum { PIPES_CMD_CONNECT=1, PIPES_CMD_DISCONNECT=2,
               PIPES_CMD_SEND=3, PIPES_CMD_QUERY_PENDING=4 } PipesCmdOp;
typedef struct { uint32_t magic; int32_t op; int32_t source;
                 int32_t dest; int32_t size; char name[32];
                 char data[64]; } PipesCmdMsg;
/* Tranche 9: MSG_REQUEST connect / disconnect / send (1..64
 * bytes verbatim, padding zero; undelivered bytes reject) /
 * query-pending (0 iff exactly size bytes wait). No receive
 * command: bytes are never discarded by message. Remote
 * rejects. */
int pipes_handle_message(const Message* msg);

PipesState* pipes_connection_state(void);
Module* pipes_connection_module(void);

#endif
