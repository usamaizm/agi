#ifndef KNOWLEDGE_H
#define KNOWLEDGE_H

/*
 * knowledge.h — taught-fact store (the `teach:`/`know:` path).
 *
 * Flat subject/relation facts taught interactively. Persists to
 * knowledge.dat (text) via save_all_stores in main.c; loads in
 * knowledge_init. Distinct from semantic_web and kg_* — three
 * stores, three owners (docs/PERSISTENCE.md).
 */

#include "module.h"
#include <stddef.h>
#include <time.h>

#define MAX_FACTS 256
#define MAX_FACT_LEN 128
#define MAX_KNOWLEDGE_OBSERVATIONS 16
#define MAX_PATTERNS 32
#define MAX_ASSOCIATIONS 64
#define MAX_CATEGORIES 16
#define MAX_INFERENCES 32

/* Source-module value main.c's `teach:` command passes to
 * knowledge_add: a fact taught interactively. Only facts added with
 * this source are mirrored into the canonical store (Milestone C,
 * Stage D); seeds (-1) and observations (other module ids) never are. */
#define KNOWLEDGE_SOURCE_TEACH 99

typedef struct {
    char pattern[64];
    int count;
    time_t last_match;
    float importance;
} Pattern;

typedef struct {
    char from[32];
    char to[32];
    float strength;
    int usage_count;
} KnowledgeAssociation;

typedef struct {
    char category[32];
    int fact_indices[32];
    int count;
} KnowledgeCategory;

typedef struct {
    char from[64];
    char to[64];
    char via[64];
    int used;
} InferenceRule;

typedef struct {
    char facts[MAX_FACTS][MAX_FACT_LEN];
    int fact_count;
    int last_learned_count;
    float learning_rate;
    int observations[MAX_KNOWLEDGE_OBSERVATIONS];
    int observation_count;
    int pattern_count;
    Pattern patterns[MAX_PATTERNS];
    int association_count;
    KnowledgeAssociation associations[MAX_ASSOCIATIONS];
    float curiosity;
    time_t last_learned_time;
    
    int category_count;
    KnowledgeCategory categories[MAX_CATEGORIES];
    int inference_count;
    InferenceRule inferences[MAX_INFERENCES];
    float meta_learning_rate;
    int successful_inferences;
} KnowledgeState;

void knowledge_init(void* state);
void knowledge_run(void* state);
void knowledge_cleanup(void* state);
int knowledge_load(KnowledgeState* k);
/* Load a knowledge.dat-format file at path into k, replacing its
 * facts. Returns 0 on success, -1 on a missing or malformed file;
 * k is left untouched on failure. */
int knowledge_load_file(const char* path, KnowledgeState* k);
/* Append-safe reload (design §9): load the file into a candidate,
 * then append facts not already present (exact match, not the
 * substring knowledge_query). Returns the number of facts appended,
 * or -1 on a missing or malformed file, with live state untouched. */
int knowledge_load_merge(KnowledgeState* k);
/* Split a "condition = result" fact into trimmed sides. Returns 1
 * when both sides are non-empty after trimming, else 0. Shared by
 * the teach mirror, the migration import, and the taught-rule read. */
int knowledge_split_rule(const char* fact, char* condition, size_t condition_size,
                         char* result, size_t result_size);

void knowledge_add(KnowledgeState* k, const char* fact, int source_module);
int knowledge_save(KnowledgeState* k);
bool knowledge_query(KnowledgeState* k, const char* fact);
int knowledge_count(KnowledgeState* k);
float knowledge_get_progress(KnowledgeState* k);
void knowledge_observe(KnowledgeState* k, int module_id);

void knowledge_learn_pattern(KnowledgeState* k, const char* text);
void knowledge_associate(KnowledgeState* k, const char* from, const char* to);
const char* knowledge_recall_associated(KnowledgeState* k, const char* key);
void knowledge_strengthen_associations(KnowledgeState* k);

void knowledge_categorize(KnowledgeState* k, const char* fact, const char* category);
const char* knowledge_recall_category(KnowledgeState* k, const char* category);
int knowledge_infer(KnowledgeState* k);

KnowledgeState* knowledge_module_state(void);
Module* knowledge_module(void);

#endif
