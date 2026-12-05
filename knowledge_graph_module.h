#ifndef KNOWLEDGE_GRAPH_MODULE_H
#define KNOWLEDGE_GRAPH_MODULE_H

#include "module.h"

#define MAX_NODES 128
#define MAX_EDGES 256

typedef struct {
    char id[64];
    char label[64];
    float weight;
    long created;
} Node;

typedef struct {
    char from[64];
    char to[64];
    char relation[32];
    float strength;
} Edge;

typedef struct {
    Node nodes[MAX_NODES];
    int node_count;
    Edge edges[MAX_EDGES];
    int edge_count;
    long last_update;
} KnowledgeGraphState;

void knowledge_graph_init(void* state);
void knowledge_graph_run(void* state);
void knowledge_graph_cleanup(void* state);

void knowledge_graph_add_node(KnowledgeGraphState* kg, const char* id, const char* label);
void knowledge_graph_add_edge(KnowledgeGraphState* kg, const char* from, const char* to, const char* relation);
const char** knowledge_graph_query(KnowledgeGraphState* kg, const char* node_id, int* result_count);

KnowledgeGraphState* knowledge_graph_module_state(void);
Module* knowledge_graph_module(void);

#endif