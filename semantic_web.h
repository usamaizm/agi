#ifndef SEMANTIC_WEB_H
#define SEMANTIC_WEB_H

/*
 * semantic_web.h — node/relation web with save-on-mutation.
 *
 * One of the live knowledge stores (distinct from knowledge.c
 * facts and the kg_* triple store). Persists to
 * semantic_web.dat on every mutation (5 call sites) and loads
 * at init. See docs/PERSISTENCE.md.
 *
 * On-disk format v2 ("# AGI-WEB 2"): pipe-delimited, fields escaped
 * ('|' -> '\|', '\' -> '\\', newline rejected on write); each edge
 * carries a derived flag (0/1) and a method string (e.g. "learned",
 * "transitive-closure") so inferred links are distinguishable from
 * learned ones. The loader still accepts v1 files (no "# AGI-WEB 2"
 * header) with all edges derived=0, method="learned", and reports
 * malformed lines via semantic_web_load_status() instead of silently
 * skipping them.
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
    int derived;      /* 1 = added by inference, 0 = learned from input */
    char method[32];  /* how the edge was created, e.g. "learned" */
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

/* Load report from the most recent semantic_web_init() call.
 * status: 0 = loaded clean, 1 = loaded with warnings (skipped_lines > 0),
 * -1 = load failed (I/O error; a missing file is an empty web, status 0).
 * first_bad_line is the 1-based physical line number of the first
 * skipped line, or 0 when no line was skipped.
 * reverse_causal_edges counts loaded causes/is_a edges whose reverse
 * (an edge of type causes or is_a in the opposite direction) also
 * exists; such edges are reported, never silently rewritten or dropped.
 */
typedef struct {
    int loaded_nodes;
    int skipped_lines;
    int first_bad_line;
    int reverse_causal_edges;
    int status;
} semantic_web_load_report;

/* AGI_OK when loaded (a missing file is an empty web, not an error). */
agi_status semantic_web_init(void);
/* Report for the most recent load (zeroed before any load). */
semantic_web_load_report semantic_web_load_status(void);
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
/* Create (or strengthen) an inferred edge: derived=1, method recorded.
 * An existing edge with the same target+type is strengthened like
 * semantic_web_link() and keeps its original derived flag and method;
 * inferred provenance is never stamped onto a learned edge. Does not
 * save; the caller saves. Returns 0 on success, -1 on bad input or a
 * full edge list. strength is clamped into [0,1]. */
int  semantic_web_link_derived(const char* from, const char* to, int type,
                               float strength, const char* method);
void semantic_web_link_by_name(const char* from, const char* to, link_type type);
float semantic_web_connection_strength(int from, int to);
int  semantic_web_related_count(int idx, link_type type);
/* Remove one edge (nodes are never deleted). Saves on success.
 * Returns 0 when the edge was removed and saved, -1 when no such edge
 * exists, the input is bad, or the save failed. */
int  semantic_web_unlink(const char* from, const char* to, int type);
void semantic_web_learn_from_input(const char* input);
int  semantic_web_generate(const char* input, char* output, int output_size);
int  semantic_web_node_count(void);
const web_node* semantic_web_node(int idx);
void semantic_web_evolve(void);
int  semantic_web_random_connected(int idx, link_type type, char* buf, int buf_size);

#endif
