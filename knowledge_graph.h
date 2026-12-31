#ifndef KNOWLEDGE_GRAPH_H
#define KNOWLEDGE_GRAPH_H

#include <stddef.h>
#include <stdint.h>
#include <time.h>
#include "port.h"

/*
 * knowledge_graph — the canonical assertion store (Milestone C, Stage A).
 *
 * The store is an array of Assertions (design §3.1): a subject/predicate/
 * object triple plus provenance (category, source type/id, method,
 * episode link), confidence, lifecycle status, wall-clock timestamps,
 * supersession/retraction links, derivation premises, and a retraction
 * reason. Ids are stable and monotonic, never reused — retracted
 * assertions stay on disk with status=retracted.
 *
 * The legacy kg_* triple API below is a compatibility adapter over the
 * assertion core: kg_add writes an assertion (SRC_LEGACY, TESTIMONIAL,
 * confidence 0.5, status PROPOSED — owner decision 2026-12-10: bare
 * triples and all legacy imports enter as PROPOSED, never ACCEPTED); kg_query returns the first matching
 * object in insertion order. Dedup stays in the module wrapper, not the
 * core.
 *
 * On-disk format is KG v2 ("# AGI-KG 2", 18 escaped-TSV columns per
 * assertion, plus an optional trailing "# DISPUTES" section). The loader
 * also accepts v1 files ("# AGI-KG 1" or no header) and upgrades each
 * triple in memory to a legacy-provenance assertion; the next save
 * writes v2. A malformed line fails the whole load with rollback, as
 * before.
 *
 * The core (everything above the KG_CORE_ONLY guard) links standalone:
 * tests/test_knowledge_graph.c compiles it with -DKG_CORE_ONLY. Event
 * publication and the retraction hook are no-ops in that build.
 */

/* Capacity (design §3.1, OQ7 decision): 4096 assertions, 256 disputes. */
#define KG_MAX_ASSERTIONS 4096
#define KG_MAX_DISPUTES 256

typedef enum { /* epistemic category */
    ASSERT_FORMAL = 1,       /* definitions, axioms, math/logic */
    ASSERT_EMPIRICAL = 2,    /* measurements, observations */
    ASSERT_INTERPRETIVE = 3, /* explanations, causal accounts, hypotheses */
    ASSERT_TESTIMONIAL = 4   /* reports, testimony, taught facts */
} AssertionCategory;

typedef enum { /* where it came from */
    SRC_USER_TEACH = 1,  /* teach: / explicit user statement */
    SRC_TEXT_PARSE = 2,  /* semantic_extract_triples pattern match */
    SRC_SENSOR = 3,      /* Milestone B typed observation, promoted */
    SRC_INFERENCE = 4,   /* derived by inference_tick / reasoning */
    SRC_EPISODIC = 5,    /* promoted from an episode */
    SRC_SYSTEM_SEED = 6, /* the 4 seeded nodes / 3 seeded edges */
    SRC_LEGACY = 7,      /* migrated from a v1 triple or knowledge.dat fact */
    SRC_API = 8,         /* programmatic adapter-API assertion (e.g. semantic_memory);
                           * implementation addition, not in the design's §3.1 list */
    SRC_LEARNING = 9     /* Milestone D4 consolidation: learned skill proposed
                           * as an assertion; always PROPOSED, never accepted
                           * by the consolidation step itself */
} AssertionSourceType;

typedef enum { /* lifecycle */
    ASSERT_PROPOSED = 1,
    ASSERT_ACCEPTED = 2,
    ASSERT_DISPUTED = 3,
    ASSERT_RETRACTED = 4
} AssertionStatus;

typedef struct {
    uint64_t id;               /* stable, monotonic; never reused */
    char subject[64];
    char predicate[32];
    char object[64];
    AssertionCategory category;
    AssertionSourceType source_type;
    char source_id[48];        /* e.g. "teach", sensor name, episode id as text */
    char method[32];           /* e.g. "pattern:causes", "transitive-closure", "teach" */
    int64_t episode_id;        /* -1 = none; links to EpisodicMemoryEntry.id */
    float confidence;          /* [0,1]; 0.5 = no information */
    AssertionStatus status;
    time_t created_at;         /* wall clock */
    time_t updated_at;         /* wall clock */
    int64_t supersedes_id;     /* -1 = none; kg_assert_supersede sets it on
                                  * BOTH assertions: the retired one points
                                  * at its replacement, the replacement
                                  * points at what it replaced */
    int64_t retracts_id;       /* -1 = none; the assertion this retracts */
    uint64_t premise_ids[4];   /* derivation premises (assertion ids); 0 = unused */
    int premise_count;
    char derivation_method[32];/* e.g. "transitive-closure", "deduct" */
    char retraction_reason[64];/* set on retraction; empty otherwise */
} Assertion;

typedef enum { /* contradiction class (design §4.1) */
    DISPUTE_FUNCTIONAL = 1, /* same (subject, functional predicate), different object */
    DISPUTE_POLARITY = 2,   /* affirmed and negated twins (NOT <predicate>) */
    DISPUTE_EVIDENCE = 3    /* evidence contradiction; detected by the reasoning
                               * consult (Stage B), never by add-time detection */
} DisputeClass;

typedef struct {
    uint64_t assertion_id_a;
    uint64_t assertion_id_b;
    DisputeClass conflict_class;
    time_t detected_at;        /* wall clock */
} Dispute;

/* Initialize the in-memory assertion store; idempotent, 0 on success, -1 on allocation failure. */
int kg_init(void);
int kg_load(const char *filename); /* 1 loaded, 0 missing, -1 malformed or I/O error */
int kg_save(const char *filename); /* 0 on success, -1 on failure */
/* Append an owned copy of a triple as a legacy-provenance assertion;
 * 0 on success, -1 on invalid input/allocation failure/cap reached. */
int kg_add(const char *subject, const char *predicate, const char *object);
/* Return a heap copy of the first matching object, or NULL; caller frees it.
 * Status-blind: matches retracted assertions too (legacy semantics).
 * Deprecated for truth-bearing reads: a hit here is not knowledge.
 * Use kg_query_status with ASSERT_ACCEPTED for that. */
char *kg_query(const char *subject, const char *predicate, const char *object); /* caller owns and must free the result */
/* Status-aware kg_query: status_filter -1 = any non-retracted,
 * otherwise an exact AssertionStatus (ASSERT_RETRACTED = retracted
 * only), mirroring kg_assert_query_all. NULL subject or an invalid
 * filter returns NULL. Caller owns and must free the result. */
char *kg_query_status(const char *subject, const char *predicate,
                      const char *object, int status_filter);
/* Free every assertion and dispute and reset the in-memory store. */
void kg_cleanup(void);

/* Propose an assertion. Returns the new id (>0) or -1 on invalid input or
 * when the 4096 cap is reached. The id is monotonic and never reused.
 * in->status is IGNORED: the store always enters the assertion as
 * PROPOSED (truth hardening 2026-12-29; only the v2 loader restores
 * an already-ACCEPTED record). created_at/updated_at default to now
 * when zero. On a
 * functional or polarity conflict the new assertion is still stored
 * (PROPOSED), both assertions are marked DISPUTED, a dispute record is
 * created, and CONFLICT_IDENTIFIED is published. */
int64_t kg_assert_add(const Assertion* in);
/* Retrieve by stable id. Returns 0 / -1. Caller provides the struct. */
int kg_assert_get(uint64_t id, Assertion* out);
/* Bounded multi-result query: all matching assertions, insertion order.
 * NULL subject/predicate/object = wildcard. status_filter: -1 = any
 * non-retracted; ASSERT_RETRACTED = retracted only; otherwise an exact
 * status. Returns the count stored (at most max_out), or -1 on bad input. */
int kg_assert_query_all(const char* subject, const char* predicate,
                        const char* object, int status_filter,
                        Assertion* out, int max_out);
/* Lifecycle transitions. Each records updated_at. Returns 0 / -1.
 * set_status to ACCEPTED always fails (-1): no basis-recording
 * promotion path has been ruled on yet (free-being gate), so
 * promotion is fail-closed rather than basis-free. set_status to
 * RETRACTED requires a non-empty reason (like retract).
 * A transition to RETRACTED fires the retraction hook (if set). */
int kg_assert_set_status(uint64_t id, AssertionStatus status, const char* reason);
int kg_assert_retract(uint64_t id, const char* reason);
/* Retire old_id in favor of new_id: old becomes RETRACTED with
 * supersedes_id=new_id, retraction_reason "superseded", updated_at set;
 * the new assertion records supersedes_id=old_id and its updated_at is
 * set. The link is deliberately recorded on BOTH assertions (not only
 * on the new one, as design §5 first worded it): a reader of the
 * retired assertion finds its replacement, and a reader of the
 * replacement finds what it replaced. Fires the retraction hook for
 * old_id. Returns 0 / -1 (either id missing, old==new, old already
 * retracted). */
int kg_assert_supersede(uint64_t old_id, uint64_t new_id);

/* In-memory dispute list (cap KG_MAX_DISPUTES). */
int kg_dispute_count(void);
int kg_dispute_get(int index, Dispute* out); /* 0 / -1 */

/* Retraction hook for Stage D: called whenever an assertion transitions
 * to RETRACTED (kg_assert_retract, kg_assert_supersede, and
 * kg_assert_set_status to RETRACTED). No-op under KG_CORE_ONLY; the
 * hook survives kg_cleanup (it is process-level, not store state). */
void kg_set_retraction_hook(void (*hook)(int64_t assertion_id));

/* Binary MSG_NOTIFY payload: a totals-only assertion against
 * the canonical assertion store. Every field must match the
 * live store exactly; in particular a report claiming more
 * ACCEPTED assertions than the store holds (a promotion no
 * explicit lifecycle transition performed) rejects untouched.
 * No assertion is ever accepted by message: adds, status
 * transitions, retractions, and supersessions stay the
 * explicit kg_* paths, and teach: mirrors stay PROPOSED.
 * Declared outside the KG_CORE_ONLY guard so harness/test
 * builds that link only the core still install the handler. */
typedef struct {
    int64_t assertion_count;
    int64_t proposed_count;
    int64_t accepted_count;
    int64_t disputed_count;
    int64_t retracted_count;
    int64_t dispute_count;
    uint64_t next_id;
} KnowledgeGraphReportMsg;

/* Real handler (dummy-handler tranche 44): MSG_NOTIFY
 * KnowledgeGraphReportMsg validates the producer-reported
 * totals. Unknown types and malformed payloads reject (-1)
 * with the store untouched. */
int knowledge_graph_handle_message(const Message* msg);

/* Handler deepening tranche 2: MSG_REQUEST command envelope.
 * ADD_PROPOSED stores one triple as PROPOSED only -- there is no
 * accept/promote command, and promotion stays gated on the
 * free-being ruling. QUERY matches subject (required) with empty
 * predicate/object as wildcards and an exact status_filter
 * (-1 = any non-retracted, otherwise an AssertionStatus); the
 * reply reports the first match's id/status/object and the match
 * count, so a PROPOSED hit is never presented as ACCEPTED.
 * Remote-origin commands reject. MSG_NOTIFY report-sync above is
 * retained as a consistency check. */
typedef enum { KG_COMMAND_ADD_PROPOSED = 1, KG_COMMAND_QUERY } KgCommand;
typedef struct {
    int command;
    int status_filter; /* QUERY only; must be 0 for ADD_PROPOSED */
    char subject[64];
    char predicate[32];
    char object[64];
} KgCommandMsg;
typedef struct {
    int command;
    int result;        /* assertion status of first match, 0 = none */
    int64_t id;        /* first match id, -1 = none */
    int64_t count;     /* matches (capped at the reply scan bound) */
    char object[64];   /* first match object, empty = none */
} KgCommandReplyMsg;

#ifndef KG_CORE_ONLY

#include "module.h"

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
