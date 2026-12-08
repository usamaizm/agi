#ifndef SEMANTIC_WEB_H
#define SEMANTIC_WEB_H

/*
 * semantic_web.h — node/relation web with save-on-mutation.
 *
 * One of the live knowledge stores (distinct from knowledge.c
 * facts and the kg_* triple store). Persists to
 * semantic_web.dat on every mutation (5 call sites) and loads
 * at init. See docs/PERSISTENCE.md.
 */

#include "error.h"

#define MAX_WEB_NODES 2048
#define MAX_WEB_EDGES 64
#define MAX_WORD_LEN 48
#define SEMANTIC_WEB_FILE "semantic_web.dat"

typedef enum {
    link_synonym,
    link_antonym,
    link_is_a,
    link_related,
    link_causes,
    link_part_of,
    link_property,
    link_usage,
    link_opposite,
    link_derived,
    link_type_count
} link_type;

extern const char* link_type_names[];

typedef struct {
    int target;
    link_type type;
    float strength;
    int observed;
} web_edge;

typedef struct {
    char word[MAX_WORD_LEN];
    web_edge edges[MAX_WEB_EDGES];
    int edge_count;
    char definition[512];
    char example[256];
    float familiarity;
    time_t last_seen;
} web_node;

/* AGI_OK when loaded (a missing file is an empty web, not an error). */
agi_status semantic_web_init(void);
/* AGI_OK when the whole web was written and closed cleanly. */
agi_status semantic_web_save(void);
int  semantic_web_find(const char* word);
int  semantic_web_add_word(const char* word);
void semantic_web_add_definition(int idx, const char* def);
void semantic_web_add_example(int idx, const char* ex);
float semantic_web_familiarity(int idx);
void semantic_web_seen(int idx);
int  semantic_web_get_or_create(const char* word);
void semantic_web_link(int from, int to, link_type type);
void semantic_web_link_by_name(const char* from, const char* to, link_type type);
float semantic_web_connection_strength(int from, int to);
int  semantic_web_related_count(int idx, link_type type);
void semantic_web_learn_from_input(const char* input);
int  semantic_web_generate(const char* input, char* output, int output_size);
int  semantic_web_node_count(void);
const web_node* semantic_web_node(int idx);
void semantic_web_evolve(void);
int  semantic_web_random_connected(int idx, link_type type, char* buf, int buf_size);

#endif
