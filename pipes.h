#ifndef PIPES_H
#define PIPES_H

#include "module.h"
#include <time.h>

#define MAX_PIPE_CONNECTIONS 16

typedef struct {
    char name[32];
    int source_port;
    int dest_port;
    int buffer_size;
    int current_size;
    int active;
} PipeConnection;

typedef struct {
    PipeConnection connections[MAX_PIPE_CONNECTIONS];
    int connection_count;
    time_t last_activity;
} PipesState;

void pipes_connection_init(void* state);
void pipes_connection_run(void* state);
void pipes_connection_cleanup(void* state);

int pipes_connect(PipesState* p, const char* name, int source, int dest);
int pipes_disconnect(PipesState* p, const char* name);
int pipes_send(PipesState* p, const char* pipe_name, const void* data, int size);
int pipes_receive(PipesState* p, const char* pipe_name, void* data, int max_size);

PipesState* pipes_connection_state(void);
Module* pipes_connection_module(void);

#endif