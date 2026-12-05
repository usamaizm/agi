#include "void.h"
#include <stdio.h>
#include <string.h>
#include <time.h>
#include <stdlib.h>

static VoidState void_state = {0};

void void_init(void* state) {
    VoidState* v = (VoidState*)state;
    v->node_count = 0;
    v->connection_count = 0;
    v->global_inhibition = 0.1f;
    v->excitation_threshold = 0.5f;
    printf("[Void] Module initialized\n");
}

void void_run(void* state) {
    VoidState* v = (VoidState*)state;
    if (!v) return;

    for (int i = 0; i < v->node_count; i++) {
        if (v->nodes[i].activation > v->excitation_threshold) {
            v->nodes[i].last_fired = time(NULL);
        }
        v->nodes[i].activation *= (1.0f - v->global_inhibition);
    }
}

void void_cleanup(void* state) {
    VoidState* v = (VoidState*)state;
    if (v) {
        printf("[Void] Nodes: %d, Connections: %d\n", v->node_count, v->connection_count);
    }
}

int void_add_node(VoidState* v, const char* label) {
    if (!v || !label || v->node_count >= MAX_VOID_NODES) return -1;

    VoidNode* n = &v->nodes[v->node_count++];
    strncpy(n->label, label, 31);
    n->activation = 0.0f;
    n->last_fired = time(NULL);

    return v->node_count - 1;
}

int void_connect(VoidState* v, int from, int to, float weight) {
    if (!v || from < 0 || from >= v->node_count || to < 0 || to >= v->node_count) return -1;
    if (v->connection_count >= MAX_VOID_CONNECTIONS) return -1;

    VoidConnection* c = &v->connections[v->connection_count++];
    c->from = from;
    c->to = to;
    c->weight = weight;

    return 0;
}

void void_fire(VoidState* v, int node_index) {
    if (!v || node_index < 0 || node_index >= v->node_count) return;

    v->nodes[node_index].activation = 1.0f;
    v->nodes[node_index].last_fired = time(NULL);

    for (int i = 0; i < v->connection_count; i++) {
        if (v->connections[i].from == node_index) {
            int target = v->connections[i].to;
            v->nodes[target].activation += v->connections[i].weight;
            if (v->nodes[target].activation > 1.0f) v->nodes[target].activation = 1.0f;
        }
    }
}

void void_inhibit(VoidState* v, float amount) {
    if (!v) return;
    v->global_inhibition = amount;
}

VoidState* void_module_state(void) {
    return &void_state;
}

Module* void_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "void", &void_state, void_init, void_run, void_cleanup);
    }
    return &m;
}