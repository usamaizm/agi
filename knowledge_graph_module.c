#include "knowledge_graph_module.h"
#include "knowledge.h"
#include "reasoning.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

static KnowledgeGraphState kg_state = {0};

void knowledge_graph_init(void* state) {
    KnowledgeGraphState* kg = (KnowledgeGraphState*)state;
    kg->node_count = 0;
    kg->edge_count = 0;
    kg->last_update = time(NULL);

    
    knowledge_graph_add_node(kg, "self", "I");
    knowledge_graph_add_node(kg, "learn", "learning");
    knowledge_graph_add_node(kg, "know", "knowledge");
    knowledge_graph_add_node(kg, "exist", "existence");

    
    knowledge_graph_add_edge(kg, "self", "learn", "enables");
    knowledge_graph_add_edge(kg, "learn", "know", "produces");
    knowledge_graph_add_edge(kg, "self", "exist", "is");
}

void knowledge_graph_add_node(KnowledgeGraphState* kg, const char* id, const char* label) {
    if (!kg || !id || !label) return;
    if (kg->node_count >= MAX_NODES) return;

    
    for (int i = 0; i < kg->node_count; i++) {
        if (strcmp(kg->nodes[i].id, id) == 0) {
            kg->nodes[i].weight = 1.0f; 
            return;
        }
    }

    strncpy(kg->nodes[kg->node_count].id, id, 63);
    kg->nodes[kg->node_count].id[63] = '\0';
    strncpy(kg->nodes[kg->node_count].label, label, 63);
    kg->nodes[kg->node_count].label[63] = '\0';
    kg->nodes[kg->node_count].weight = 0.5f;
    kg->nodes[kg->node_count].created = time(NULL);
    kg->node_count++;
}

void knowledge_graph_add_edge(KnowledgeGraphState* kg, const char* from, const char* to, const char* relation) {
    if (!kg || !from || !to || !relation) return;
    if (kg->edge_count >= MAX_EDGES) return;

    
    for (int i = 0; i < kg->edge_count; i++) {
        if (strcmp(kg->edges[i].from, from) == 0 &&
            strcmp(kg->edges[i].to, to) == 0 &&
            strcmp(kg->edges[i].relation, relation) == 0) {
            kg->edges[i].strength = 1.0f; 
            return;
        }
    }

    strncpy(kg->edges[kg->edge_count].from, from, 63);
    kg->edges[kg->edge_count].from[63] = '\0';
    strncpy(kg->edges[kg->edge_count].to, to, 63);
    kg->edges[kg->edge_count].to[63] = '\0';
    strncpy(kg->edges[kg->edge_count].relation, relation, 31);
    kg->edges[kg->edge_count].relation[31] = '\0';
    kg->edges[kg->edge_count].strength = 0.7f;
    kg->edge_count++;
}

const char** knowledge_graph_query(KnowledgeGraphState* kg, const char* node_id, int* result_count) {
    if (!kg || !node_id || !result_count) return NULL;

    static char results[10][64];
    static const char* result_ptrs[10];
    *result_count = 0;

    for (int i = 0; i < kg->edge_count && *result_count < 10; i++) {
        if (strcmp(kg->edges[i].from, node_id) == 0) {
            strncpy(results[*result_count], kg->edges[i].to, 63);
            results[*result_count][63] = '\0';
            result_ptrs[*result_count] = results[*result_count];
            (*result_count)++;
        }
    }

    return result_ptrs;
}

void knowledge_graph_run(void* state) {
    KnowledgeGraphState* kg = (KnowledgeGraphState*)state;
    SystemContext* ctx = agi_context();
    if (!kg || !ctx) return;

    KnowledgeState* k = knowledge_module_state();
    ReasoningState* r = reasoning_module_state();

    
    if (k && rand() % 100 < 10) {
        
        for (int i = 0; i < 3 && i < k->fact_count; i++) {
            char node_id[64];
            snprintf(node_id, 64, "fact_%d", i);
            knowledge_graph_add_node(kg, node_id, k->facts[i]);
        }

        
        if (k->fact_count >= 2) {
            char from[64], to[64];
            snprintf(from, 64, "fact_0");
            snprintf(to, 64, "fact_1");
            knowledge_graph_add_edge(kg, from, to, "relates_to");
        }
    }

    
    if (r && r->conclusion_count > 0 && rand() % 100 < 5) {
        for (int i = 0; i < r->conclusion_count && i < 3; i++) {
            char node_id[64];
            snprintf(node_id, 64, "concl_%d", i);
            knowledge_graph_add_node(kg, node_id, r->conclusions[i].conclusion);

            
            knowledge_graph_add_edge(kg, "self", node_id, "thinks");
        }
    }

    
    for (int i = 0; i < kg->edge_count; i++) {
        kg->edges[i].strength *= 0.999f;
        if (kg->edges[i].strength < 0.1f) kg->edges[i].strength = 0.1f;
    }

    
    for (int i = 0; i < kg->node_count; i++) {
        kg->nodes[i].weight *= 0.999f;
        if (kg->nodes[i].weight < 0.1f) kg->nodes[i].weight = 0.1f;
    }

    
    float connectivity = (float)kg->edge_count / MAX_EDGES;
    if (connectivity > 0.3f) {
        emit_action(ctx, 1, connectivity * 0.3f, 3); 
    }

    kg->last_update = time(NULL);
}

void knowledge_graph_cleanup(void* state) {
    KnowledgeGraphState* kg = (KnowledgeGraphState*)state;
    if (kg) {
        printf("[Knowledge Graph] Nodes: %d, Edges: %d\n", kg->node_count, kg->edge_count);
    }
}

KnowledgeGraphState* knowledge_graph_module_state(void) {
    return &kg_state;
}

Module* knowledge_graph_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "knowledge_graph", &kg_state, 
                      knowledge_graph_init, knowledge_graph_run, knowledge_graph_cleanup);
    }
    return &m;
}