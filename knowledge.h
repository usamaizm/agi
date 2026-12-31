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
#include "port.h"
#include <stddef.h>
#include <stdint.h>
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
    /* Set by knowledge_save: 1 when the latest save failed (the live
     * facts are newer than knowledge.dat). Cleared by the next
     * successful save. Teach/query slice: a failed save must be
     * surfaced to the user instead of a false "I will remember"
     * confirmation, and the fact is never silently dropped (dirty,
     * not rollback — see docs/PERSISTENCE.md). */
    int save_dirty;
    /* Startup knowledge.dat load result; coordinator checks file presence
     * to distinguish first-run absence from a malformed snapshot. */
    int load_status;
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

/* Status codes for knowledge_teach (teach/query validation slice).
 * OK means the fact is stored in memory, mirrored into the canonical
 * store as PROPOSED, and saved to knowledge.dat and
 * knowledge_graph.dat. SAVE_FAILED means the fact is in memory (and
 * the legacy store is marked dirty via save_dirty when its save
 * failed) but a save failed — the caller must report the failure
 * instead of confirming the rule. MIRROR_FAILED means the legacy
 * fact is stored and saved but the canonical mirror failed — the
 * rule is recallable through the legacy path but has no canonical
 * candidate. DUPLICATE changes nothing. */
typedef enum {
    KNOWLEDGE_TEACH_OK = 0,
    KNOWLEDGE_TEACH_DUPLICATE = 1,
    KNOWLEDGE_TEACH_INVALID = 2,
    KNOWLEDGE_TEACH_STORE_FULL = 3,
    KNOWLEDGE_TEACH_SAVE_FAILED = 4,
    KNOWLEDGE_TEACH_MIRROR_FAILED = 5
} KnowledgeTeachStatus;

/* Stores a fact in memory (skipping duplicates). Returns 1 on a
 * stored fact, 0 if the fact was already present (nothing changed),
 * and -1 for a bad argument, a full store, or a failed canonical
 * mirror (teach source only; in the mirror-failed case the legacy
 * fact is still stored). A teach-source fact that does not split
 * into "condition = result" is stored legacy-only and returns 1:
 * the mirror is silently skipped, which is why the public teach
 * path validates first via knowledge_teach. knowledge_add saves the
 * legacy file every 10 facts as a safety net and ignores that
 * save's result, so it is NOT the teach persistence contract:
 * callers that must confirm persistence should use knowledge_teach,
 * which saves both stores and reports failure.
 * NOTE: the duplicate check is a substring search (knowledge_query):
 * adding "sky = blueberry" after "sky = blue" is a duplicate. */
int knowledge_add(KnowledgeState* k, const char* fact, int source_module);
int knowledge_save(KnowledgeState* k);
bool knowledge_query(KnowledgeState* k, const char* fact);
int knowledge_count(KnowledgeState* k);
float knowledge_get_progress(KnowledgeState* k);
/* Owner ruling 2026-12-19: random knowledge dynamics are removed.
 * A module id alone carries no observed content, so this former
 * random-fact generator is now a documented no-op: real
 * observations enter through knowledge_add with their actual
 * content and source, and nothing is invented here. */
void knowledge_observe(KnowledgeState* k, int module_id);

void knowledge_learn_pattern(KnowledgeState* k, const char* text);
void knowledge_associate(KnowledgeState* k, const char* from, const char* to);
const char* knowledge_recall_associated(KnowledgeState* k, const char* key);
void knowledge_strengthen_associations(KnowledgeState* k);

void knowledge_categorize(KnowledgeState* k, const char* fact, const char* category);
const char* knowledge_recall_category(KnowledgeState* k, const char* category);
int knowledge_infer(KnowledgeState* k);

/* Binary MSG_NOTIFY payload: a totals-only assertion against
 * the live knowledge module state. Every field must match
 * current state exactly, including curiosity (which no longer
 * drifts on a tick); a report claiming different totals
 * rejects untouched. No fact is ever accepted by message:
 * teaching stays the explicit knowledge_teach path (PROPOSED
 * only) and a message can neither add a fact nor promote one. */
typedef struct {
    int64_t fact_count;
    int64_t last_learned_count;
    int64_t observation_count;
    int64_t pattern_count;
    int64_t association_count;
    int64_t category_count;
    int64_t inference_count;
    int64_t successful_inferences;
    int64_t save_dirty; /* exactly 0 or 1 */
    float curiosity;
    float learning_rate;
    float meta_learning_rate;
} KnowledgeReportMsg;

/* Real handler (dummy-handler tranche 44): MSG_NOTIFY
 * KnowledgeReportMsg validates the producer-reported totals.
 * Unknown types and malformed payloads reject (-1) with
 * state untouched. */
int knowledge_handle_message(const Message* msg);

/* Handler deepening tranche 2: MSG_REQUEST command envelope.
 * TEACH runs the public knowledge_teach path (rule stored and
 * mirrored into the canonical store as PROPOSED only; no message
 * accepts or promotes knowledge). QUERY answers exact-fact
 * presence in the legacy store. Reply result carries the
 * KnowledgeTeachStatus for TEACH, 1/0 found for QUERY.
 * Remote-origin commands reject; MSG_NOTIFY report-sync retained. */
typedef enum { KNOWLEDGE_COMMAND_TEACH = 1, KNOWLEDGE_COMMAND_QUERY } KnowledgeCommand;
typedef struct {
    int command;
    char fact[MAX_FACT_LEN];
} KnowledgeCommandMsg;
typedef struct {
    int command;
    int result;
    int64_t value;     /* fact_count after the command */
    float value_f;
    char text[64];
} KnowledgeCommandReplyMsg;

KnowledgeState* knowledge_module_state(void);
Module* knowledge_module(void);

/* Teach a "condition = result" rule through the public teach path and
 * persist it (teach/query validation slice). Validates the rule shape,
 * stores the fact, mirrors it into the canonical store as PROPOSED,
 * and saves both stores; returns a KnowledgeTeachStatus. On
 * SAVE_FAILED the fact stays in memory and the store is marked dirty
 * (save_dirty); the next successful save persists it. No promotion
 * happens here: the mirrored fact stays PROPOSED. */
int knowledge_teach(KnowledgeState* k, const char* fact);

#endif
