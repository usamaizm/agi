#ifndef NEURAL_H
#define NEURAL_H

#include "module.h"

#define NEURAL_MAX_NODES 128
#define NEURAL_MAX_CONNECTIONS 256

typedef struct {
    char name[48];
    float activation;
    float bias;
    int active;
} NeuralNode;

typedef struct {
    int from_index;
    int to_index;
    float weight;
    int enabled;
} NeuralConnection;

typedef struct {
    NeuralNode nodes[NEURAL_MAX_NODES];
    NeuralConnection connections[NEURAL_MAX_CONNECTIONS];
    int node_count;
    int connection_count;
    float last_total_activation;
} NeuralState;

void neural_init(void* state);
void neural_run(void* state);
void neural_cleanup(void* state);

int neural_add_node(NeuralState* ns, const char* name, float bias);
int neural_connect(NeuralState* ns, int from_index, int to_index, float weight);
int neural_set_activation(NeuralState* ns, int index, float activation);
float neural_total_activation(NeuralState* ns);

NeuralState* neural_module_state(void);
Module* neural_module(void);

#endif
