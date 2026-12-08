#ifndef KNOWLEDGE_GRAPH_H
#define KNOWLEDGE_GRAPH_H

#include <stddef.h>

/*
 * knowledge_graph — the tested kg_* triple core, plus the registered
 * knowledge_graph module wrapped around it.
 *
 * The kg_* API below is the supported core: a subject/predicate/object
 * triple store with save/load, tested standalone by
 * tests/test_knowledge_graph.c (compiled with KG_CORE_ONLY so the core
 * links without the module system).
 *
 * The module wrapper (knowledge_graph_* below, folded in from the
 * former knowledge_graph_module, 2026-12-05 checkup / issue #11)
 * registers the core as the "knowledge_graph" module so the shipped
 * binary actually uses it. The former module's node/edge API is
 * preserved, implemented on triples: add_node(id, label) stores
 * (id, "label", label); add_edge(from, to, relation) stores
 * (from, relation, to); query returns the objects of a subject's
 * triples. The old unpersisted Node/Edge arrays and their weight/
 * strength decay are gone — the triple store is the implementation.
 */

/* Initialize the in-memory triple store; idempotent, 0 on success, -1 on allocation failure. */
int kg_init(void);
int kg_load(const char *filename); /* 1 loaded, 0 missing, -1 malformed or I/O error */
int kg_save(const char *filename); /* 0 on success, -1 on failure */
/* Append an owned copy of a triple; 0 on success, -1 on invalid input/allocation failure. */
int kg_add(const char *subject, const char *predicate, const char *object);
/* Return a heap copy of the first matching object, or NULL; caller frees it. */
char *kg_query(const char *subject, const char *predicate, const char *object); /* caller owns and must free the result */
/* Free every triple and reset the in-memory store. */
void kg_cleanup(void);

#ifndef KG_CORE_ONLY

#include "module.h"
#include <time.h>

typedef struct {
    int node_count;
    int edge_count;
    time_t last_update;
} KnowledgeGraphState;

void knowledge_graph_init(void* state);
int knowledge_graph_reload(void);
int knowledge_graph_load_status(void);
void knowledge_graph_run(void* state);
void knowledge_graph_cleanup(void* state);

/* Add a label triple unless the node already has a label. */
void knowledge_graph_add_node(KnowledgeGraphState* kg, const char* id, const char* label);
/* Add (from, relation, to) unless that exact triple already exists. */
void knowledge_graph_add_edge(KnowledgeGraphState* kg, const char* from, const char* to, const char* relation);
/* Return up to ten object strings in static storage; invalidated by next call. */
const char** knowledge_graph_query(KnowledgeGraphState* kg, const char* node_id, int* result_count);

KnowledgeGraphState* knowledge_graph_module_state(void);
Module* knowledge_graph_module(void);

#endif /* KG_CORE_ONLY */

#endif
