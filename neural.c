#include "neural.h"
#include <string.h>

static NeuralState state = {0};

static float neural_clamp(float value) {
    if (value < 0.0f) return 0.0f;
    if (value > 1.0f) return 1.0f;
    return value;
}

void neural_init(void* state_ptr) {
    NeuralState* ns = (NeuralState*)state_ptr;
    if (!ns) return;
    memset(ns, 0, sizeof(NeuralState));
}

void neural_run(void* state_ptr) {
    NeuralState* ns = (NeuralState*)state_ptr;
    if (!ns) return;

    for (int i = 0; i < ns->connection_count; i++) {
        NeuralConnection* c = &ns->connections[i];
        if (!c->enabled) continue;
        if (c->from_index < 0 || c->from_index >= ns->node_count) continue;
        if (c->to_index < 0 || c->to_index >= ns->node_count) continue;
        float signal = ns->nodes[c->from_index].activation * c->weight;
        ns->nodes[c->to_index].activation = neural_clamp(ns->nodes[c->to_index].activation + signal + ns->nodes[c->to_index].bias);
    }

    ns->last_total_activation = neural_total_activation(ns);
}

void neural_cleanup(void* state_ptr) {
    (void)state_ptr;
}

int neural_add_node(NeuralState* ns, const char* name, float bias) {
    if (!ns || !name || ns->node_count >= NEURAL_MAX_NODES) return -1;
    NeuralNode* node = &ns->nodes[ns->node_count++];
    strncpy(node->name, name, sizeof(node->name) - 1);
    node->name[sizeof(node->name) - 1] = '\0';
    node->activation = 0.0f;
    node->bias = bias;
    node->active = 1;
    return ns->node_count - 1;
}

int neural_connect(NeuralState* ns, int from_index, int to_index, float weight) {
    if (!ns || ns->connection_count >= NEURAL_MAX_CONNECTIONS) return -1;
    if (from_index < 0 || from_index >= ns->node_count) return -1;
    if (to_index < 0 || to_index >= ns->node_count) return -1;
    NeuralConnection* c = &ns->connections[ns->connection_count++];
    c->from_index = from_index;
    c->to_index = to_index;
    c->weight = weight;
    c->enabled = 1;
    return ns->connection_count - 1;
}

int neural_set_activation(NeuralState* ns, int index, float activation) {
    if (!ns || index < 0 || index >= ns->node_count) return -1;
    ns->nodes[index].activation = neural_clamp(activation);
    return 0;
}

float neural_total_activation(NeuralState* ns) {
    if (!ns || ns->node_count == 0) return 0.0f;
    float total = 0.0f;
    for (int i = 0; i < ns->node_count; i++) {
        total += ns->nodes[i].activation;
    }
    return total;
}

NeuralState* neural_module_state(void) {
    return &state;
}

Module* neural_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "neural", &state, neural_init, neural_run, neural_cleanup);
    }
    return &m;
}
