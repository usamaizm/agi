#ifndef VOID_H
#define VOID_H

#include "module.h"
#include <time.h>

#define MAX_VOID_NODES 32
#define MAX_VOID_CONNECTIONS 8

typedef struct {
    char label[32];
    float activation;
    time_t last_fired;
} VoidNode;

typedef struct {
    int from;
    int to;
    float weight;
} VoidConnection;

typedef struct {
    VoidNode nodes[MAX_VOID_NODES];
    int node_count;
    VoidConnection connections[MAX_VOID_CONNECTIONS];
    int connection_count;
    float global_inhibition;
    float excitation_threshold;
} VoidState;

void void_init(void* state);
void void_run(void* state);
void void_cleanup(void* state);

int void_add_node(VoidState* v, const char* label);
int void_connect(VoidState* v, int from, int to, float weight);
void void_fire(VoidState* v, int node_index);
void void_inhibit(VoidState* v, float amount);

VoidState* void_module_state(void);
Module* void_module(void);

#endif