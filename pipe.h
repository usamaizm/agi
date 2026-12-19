#ifndef PIPE_H
#define PIPE_H

#include "module.h"
#include "port.h"
#include <time.h>

#define PIPE_BUFFER_SIZE 64
#define MAX_PIPE_INSTANCES 8

typedef struct {
    char buffer[PIPE_BUFFER_SIZE];
    int head;
    int tail;
    int count;
    int source_port;
    int dest_port;
    int active;
} Pipe;

typedef struct {
    Pipe pipes[MAX_PIPE_INSTANCES];
    int pipe_count;
    time_t last_activity; /* 0 until an accepted write */
} PipeManagerState;

/* Reset one pipe empty between the given endpoints. Negative
 * endpoints leave it inactive rather than inventing a route. */
void pipe_init(Pipe* p, int source, int dest);
/* Write all of data or nothing; returns len or -1. A write
 * that does not fit rejects with the pipe untouched instead
 * of silently truncating. */
int pipe_write(Pipe* p, const char* data, int len);
int pipe_read(Pipe* p, char* data, int max_len);
int pipe_available(Pipe* p);
int pipe_full(Pipe* p);

void pipes_init(void* state);
void pipes_run(void* state);
void pipes_cleanup(void* state);

/* Binary MSG_NOTIFY payload for pipe_handle_message. */
typedef struct {
    int source_port;     /* >= 0, as reported */
    int dest_port;       /* >= 0, as reported */
} PipeCreateMsg;

/* Real handler (dummy-handler tranche 11): MSG_NOTIFY
 * PipeCreateMsg appends one empty pipe exactly and writes
 * nothing. Unknown types and malformed payloads reject (-1)
 * with state untouched. */
int pipe_handle_message(const Message* msg);

PipeManagerState* pipes_module_state(void);
Module* pipes_module(void);

#endif
