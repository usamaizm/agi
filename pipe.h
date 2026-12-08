#ifndef PIPE_H
#define PIPE_H

#include "module.h"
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
    time_t last_activity;
} PipeManagerState;

void pipe_init(Pipe* p, int source, int dest);
int pipe_write(Pipe* p, const char* data, int len);
int pipe_read(Pipe* p, char* data, int max_len);
int pipe_available(Pipe* p);
int pipe_full(Pipe* p);

void pipes_init(void* state);
void pipes_run(void* state);
void pipes_cleanup(void* state);

PipeManagerState* pipes_module_state(void);
Module* pipes_module(void);

#endif