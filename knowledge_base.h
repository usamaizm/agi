#ifndef KNOWLEDGE_BASE_H
#define KNOWLEDGE_BASE_H

/*
 * knowledge_base — unified self/world knowledge (owner direction
 * 2026-12-21: "There should also be a self_map, self_model,
 * world_model, etc. type knowledge_base").
 *
 * One store, three domains, one query surface:
 *  - self_map: module topology — nodes (kind, keystone tier,
 *    presence) and edges (declared vs learned routes).
 *  - self_model: capabilities and limits with honesty levels.
 *    A capability is UNKNOWN, CLAIMED, VERIFIED, or ABSENT;
 *    VERIFIED requires recorded evidence, never assertion alone.
 *  - world_model: spatial/temporal facts carrying epistemic
 *    status. Facts enter PROPOSED; promotion to ACCEPTED requires
 *    a recorded basis; retraction is explicit and retained.
 *
 * This complements, and does not replace, knowledge_graph (the
 * canonical assertion store) and the world_model stock module:
 * it is the unified query layer the three domains share, beside
 * node_bus, not a registered stock module. Production callers:
 * production_callers (`self` command) and the harness, which
 * populates self_map/self_model from measured wiring during
 * harness_connect (world_model starts empty). Fail-closed:
 * invalid, duplicate, oversize, or inconsistent
 * input rejects with the store untouched; nothing is truncated,
 * guessed, or silently promoted.
 */

#include <stddef.h>
#include <stdint.h>

#define KB_MAX_NODES 512
#define KB_MAX_EDGES 1024
#define KB_MAX_CAPABILITIES 256
#define KB_MAX_FACTS 1024
#define KB_NAME_MAX 48
#define KB_TEXT_MAX 96

typedef enum {
    KB_OK = 0,
    KB_ERR_INVALID = -1,
    KB_ERR_DUPLICATE = -2,
    KB_ERR_NOT_FOUND = -3,
    KB_ERR_FULL = -4,
    KB_ERR_STATE = -5
} KbResult;

/* ---- self_map ---- */
typedef enum { KB_NODE_MODULE = 1, KB_NODE_INFRA, KB_NODE_EXTERNAL, KB_NODE_LEGACY } KbNodeKind;
typedef enum { KB_TIER_UNKNOWN = 0, KB_TIER_KEYSTONE, KB_TIER_SUPPORTING, KB_TIER_MERGE, KB_TIER_REMOVE } KbTier;
typedef enum { KB_PRESENCE_UNKNOWN = 0, KB_PRESENCE_PRESENT, KB_PRESENCE_ABSENT } KbPresence;

typedef struct {
    char name[KB_NAME_MAX];
    KbNodeKind kind;
    KbTier tier;
    KbPresence presence;
} KbNode;

typedef struct {
    char from[KB_NAME_MAX];
    char to[KB_NAME_MAX];
    char relation[KB_NAME_MAX];
    int learned; /* 0 declared/explicit, 1 learned from descriptors */
} KbEdge;

/* ---- self_model ---- */
typedef enum {
    KB_CAP_UNKNOWN = 0,
    KB_CAP_CLAIMED,
    KB_CAP_VERIFIED,
    KB_CAP_ABSENT
} KbCapabilityLevel;

typedef struct {
    char name[KB_NAME_MAX];
    KbCapabilityLevel level;
    char limit[KB_TEXT_MAX]; /* stated limit, may be empty */
    uint32_t evidence;       /* recorded evidence count */
} KbCapability;

/* ---- world_model ---- */
typedef enum { KB_FACT_PROPOSED = 1, KB_FACT_ACCEPTED, KB_FACT_RETRACTED } KbFactStatus;
typedef enum {
    KB_BASIS_NONE = 0,
    KB_BASIS_MATHEMATICAL,
    KB_BASIS_CORROBORATION,
    KB_BASIS_PREDICTION,
    KB_BASIS_SCRIPTURAL,
    KB_BASIS_MEASUREMENT
} KbBasis;

typedef struct {
    uint32_t id; /* monotonic, never reused */
    char subject[KB_NAME_MAX];
    char predicate[KB_NAME_MAX];
    char object[KB_NAME_MAX];
    char source[KB_NAME_MAX];
    KbFactStatus status;
    KbBasis basis;       /* required non-NONE when ACCEPTED */
    double confidence;   /* finite 0..1 */
    int has_spatial;
    int32_t cell[3];     /* regular-grid cell, valid if has_spatial */
    int64_t valid_from;  /* 0 = unbounded start */
    int64_t valid_until; /* 0 = unbounded end; else >= valid_from */
} KbFact;

typedef struct {
    KbNode nodes[KB_MAX_NODES];
    size_t node_count;
    KbEdge edges[KB_MAX_EDGES];
    size_t edge_count;
    KbCapability capabilities[KB_MAX_CAPABILITIES];
    size_t capability_count;
    KbFact facts[KB_MAX_FACTS];
    size_t fact_count;
    uint32_t next_fact_id;
} KnowledgeBase;

void kb_init(KnowledgeBase* kb);

/* self_map */
int kb_map_add_node(KnowledgeBase* kb, const char* name, KbNodeKind kind,
                    KbTier tier, KbPresence presence);
int kb_map_set_presence(KnowledgeBase* kb, const char* name, KbPresence presence);
int kb_map_add_edge(KnowledgeBase* kb, const char* from, const char* to,
                    const char* relation, int learned);
const KbNode* kb_map_find(const KnowledgeBase* kb, const char* name);
/* Neighbors of name (either direction); writes up to cap names,
 * returns total neighbor count (may exceed cap; truncation is
 * reported by the return value, never hidden). -1 on bad input. */
int kb_map_neighbors(const KnowledgeBase* kb, const char* name,
                     char (*out)[KB_NAME_MAX], size_t cap);
size_t kb_map_count_tier(const KnowledgeBase* kb, KbTier tier);

/* self_model */
int kb_model_set_capability(KnowledgeBase* kb, const char* name,
                            KbCapabilityLevel level, const char* limit,
                            uint32_t evidence);
const KbCapability* kb_model_capability(const KnowledgeBase* kb, const char* name);

/* world_model: insert always PROPOSED (basis NONE). */
int kb_world_add_fact(KnowledgeBase* kb, const char* subject, const char* predicate,
                      const char* object, const char* source, double confidence,
                      const int32_t* cell_or_null, int64_t valid_from,
                      int64_t valid_until, uint32_t* out_id);
int kb_world_promote(KnowledgeBase* kb, uint32_t id, KbBasis basis);
int kb_world_retract(KnowledgeBase* kb, uint32_t id);
const KbFact* kb_world_fact(const KnowledgeBase* kb, uint32_t id);
/* Query: NULL subject/predicate = wildcard; status 0 = any.
 * Writes up to cap fact ids, returns total matches. */
int kb_world_query(const KnowledgeBase* kb, const char* subject,
                   const char* predicate, int status,
                   uint32_t* out_ids, size_t cap);
/* Facts whose spatial cell lies in the inclusive box. */
int kb_world_query_box(const KnowledgeBase* kb, const int32_t lo[3],
                       const int32_t hi[3], int status,
                       uint32_t* out_ids, size_t cap);
/* Facts valid at time t (unbounded ends always valid). */
int kb_world_query_at(const KnowledgeBase* kb, int64_t t, int status,
                      uint32_t* out_ids, size_t cap);
size_t kb_world_count_status(const KnowledgeBase* kb, KbFactStatus status);

/* ---- world_model persistence ----
 * Durable across invocations: kb_world_save writes the world facts
 * (only that domain — self_map/self_model are rebuilt from measured
 * wiring each invocation and are never restored from disk, so a
 * stale file cannot claim presence or VERIFIED capability) to
 * "<path>.tmp", fsyncs, renames over <path>, and fsyncs the parent
 * directory (POSIX). A failed save leaves the previous file intact.
 * Returns 0 on success, -1 on invalid state or I/O failure.
 *
 * kb_world_load is an import, and imports enter PROPOSED: a fact
 * stored ACCEPTED loads as PROPOSED with basis NONE and must be
 * re-promoted in-process with a recorded basis — editing the file
 * cannot promote knowledge. RETRACTED facts stay retracted (a load
 * never resurrects them). Fact ids and next_fact_id are preserved,
 * so ids are never reused across invocations. Loading replaces
 * only the world facts; self_map/self_model in *kb are preserved.
 * The whole file is validated (header, counts, strict fields,
 * duplicate/ordering rules, FNV-1a checksum, end marker) into a
 * candidate first: a malformed file leaves *kb untouched.
 * Returns 1 loaded, 0 file missing (*kb untouched), -1 malformed
 * or I/O error (*kb untouched). */
#define KB_WORLD_DEFAULT_PATH "knowledge_base.dat"
int kb_world_save(const KnowledgeBase* kb, const char* path);
int kb_world_load(KnowledgeBase* kb, const char* path);

#endif
