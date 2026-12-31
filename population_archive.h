#ifndef POPULATION_ARCHIVE_H
#define POPULATION_ARCHIVE_H

/* Population archive: islands + MAP-Elites niches + evaluator cascade
 * (frontier slice 5, AlphaEvolve-shaped search infrastructure).
 *
 * Infrastructure beside platonic/rsi_loop, not a registered stock
 * module and with no production caller yet. It retains a diverse
 * population of candidates (codegen programs, RSI micro-proposals)
 * instead of a single champion:
 *
 *   - MAP-Elites niches: each candidate carries a 2-D behaviour
 *     descriptor in [0,1]^2, binned into a grid. A candidate competes
 *     only with the incumbent of its own cell, so a lower-scoring
 *     candidate in an empty niche is retained while a lower-scoring
 *     duplicate of a filled niche is rejected. Diversity survives
 *     selection pressure by construction.
 *   - Islands: several independent archives. Candidates never compete
 *     across islands; migration is an explicit, counted copy of one
 *     island's elite into another island, where it must still win its
 *     cell there. Isolation preserves distinct search lineages.
 *   - Evaluator cascade: stages ordered cheap -> expensive, each with
 *     a pass threshold. Evaluation short-circuits at the first failed
 *     stage, so expensive evaluators only run on candidates that
 *     already passed the cheap ones. Stage order (non-decreasing
 *     cost) is validated fail-closed before anything runs.
 *   - Emergence feed: the retained population can be exported as
 *     nodes (measured scores, descriptors, island) plus interaction
 *     edges (descriptor distance within a caller radius), which is
 *     the real-population input the emergence percolation sweep
 *     needs instead of caller-supplied estimates. A giant-component
 *     fraction over that graph is provided as the continuous metric;
 *     the shuffled null and any candidate determination belong to
 *     the emergence layer, not here.
 *
 * Honest limits: candidate only. This archive promotes nothing,
 * accepts no knowledge, integrates no code, and runs no evaluator
 * itself (cascade stages are caller callbacks). Scores are whatever
 * the caller's evaluator measured; discoveries are only as good as
 * that evaluator. Exported emergence records carry constant gate
 * flags (sandbox + held-out required, promotes=0,
 * knowledge_accepted=0) so a percolation signal can only ever seed
 * an ordinary gated RSI proposal.
 */

#include <stddef.h>

#define POPARCH_MAX_ISLANDS 8
#define POPARCH_GRID 8 /* cells per descriptor axis, per island */
#define POPARCH_CELLS_PER_ISLAND (POPARCH_GRID * POPARCH_GRID)
#define POPARCH_MAX_ENTRIES (POPARCH_MAX_ISLANDS * POPARCH_CELLS_PER_ISLAND)
#define POPARCH_ID_MAX 64
#define POPARCH_MAX_STAGES 8
#define POPARCH_MAX_EDGES 4096

typedef enum {
    POPARCH_OK = 0,
    POPARCH_ERR_INVALID = -1, /* NULL, non-finite, out-of-range input */
    POPARCH_ERR_EMPTY = -2,   /* island/archive has no entries */
    POPARCH_ERR_ORDER = -3    /* cascade stages not cheap -> expensive */
} PoparchStatus;

typedef enum {
    POPARCH_REJECTED = 0, /* lost its cell to the incumbent */
    POPARCH_INSERTED = 1, /* filled an empty cell */
    POPARCH_REPLACED = 2  /* beat the incumbent of its cell */
} PoparchOutcome;

typedef struct {
    char id[POPARCH_ID_MAX]; /* caller identity, e.g. candidate digest */
    double descriptor[2];    /* behaviour coordinates, each in [0,1] */
    double score;            /* measured by caller's evaluator, finite */
    unsigned int generation; /* caller bookkeeping, carried verbatim */
    int occupied;
} PoparchEntry;

typedef struct {
    PoparchEntry cells[POPARCH_MAX_ISLANDS][POPARCH_CELLS_PER_ISLAND];
    size_t island_count;
    size_t entries;      /* occupied cells across all islands */
    size_t inserted;     /* lifetime counters, exact */
    size_t replaced;
    size_t rejected;
    size_t migrations;   /* explicit cross-island copies attempted */
} PoparchArchive;

/* One evaluator-cascade stage. Stages must be supplied in
 * non-decreasing cost order; the archive refuses to run a cascade
 * that would spend expensive evaluation before cheap rejection. */
typedef struct {
    double cost;      /* caller units, finite, >= 0 */
    double threshold; /* score must reach this to continue, finite */
} PoparchStage;

/* Returns the candidate's measured score at this stage, or a
 * non-finite value to fail closed (treated as a failed stage). */
typedef double (*PoparchEvalFn)(void *ctx, size_t stage_index);

typedef struct {
    size_t stages_run;   /* stages actually evaluated (short-circuit) */
    size_t failed_stage; /* valid only when passed == 0 */
    int passed;          /* 1: every stage met its threshold */
    double cost_spent;   /* sum of costs of stages actually run */
    double cost_saved;   /* sum of costs skipped by short-circuit */
    double final_score;  /* last stage score measured */
} PoparchCascadeResult;

/* Emergence-feed export: one node per retained candidate. */
typedef struct {
    char id[POPARCH_ID_MAX];
    double descriptor[2];
    double score; /* measured, carried verbatim */
    size_t island;
} PoparchNode;

typedef struct {
    size_t a, b; /* node indices, a < b */
} PoparchEdge;

typedef struct {
    size_t nodes;
    size_t edges;
    double giant_fraction; /* largest component / nodes, in [0,1] */
    /* Constant gates: an emergence signal over this population may
     * seed a proposal, never promote one or accept knowledge. */
    int requires_sandbox;
    int requires_heldout;
    int promotes;
    int knowledge_accepted;
} PoparchEmergenceFeed;

/* Initialise an archive with 1..POPARCH_MAX_ISLANDS islands. */
PoparchStatus poparch_init(PoparchArchive *archive, size_t island_count);

/* Offer a candidate to one island. It competes only with its own
 * cell's incumbent and must beat it by more than epsilon (>= 0) to
 * replace it. On POPARCH_OK, *outcome (if non-NULL) says what
 * happened; invalid input changes no state. */
PoparchStatus poparch_offer(PoparchArchive *archive, size_t island,
                            const char *id, const double descriptor[2],
                            double score, unsigned int generation,
                            double epsilon, PoparchOutcome *outcome);

/* Explicit migration: copy the best entry of src_island into
 * dst_island, where it competes for its cell like any candidate.
 * The source entry is retained. Counted whether or not it wins. */
PoparchStatus poparch_migrate(PoparchArchive *archive, size_t src_island,
                              size_t dst_island, double epsilon,
                              PoparchOutcome *outcome);

/* Deterministic tournament parent selection within one island:
 * draws `tournament` occupied cells using the caller's xorshift
 * state (must be non-zero) and returns the best by score. Same
 * state in, same parent out. */
PoparchStatus poparch_select_parent(const PoparchArchive *archive,
                                    size_t island, size_t tournament,
                                    unsigned int *rng_state,
                                    PoparchEntry *out);

/* Coverage in [0,1]: occupied cells / total cells (all islands, or
 * one island when island < island_count; pass POPARCH_MAX_ISLANDS
 * for the whole archive). QD score: sum of incumbent scores. */
double poparch_coverage(const PoparchArchive *archive, size_t island);
double poparch_qd_score(const PoparchArchive *archive);

/* Run the evaluator cascade cheap -> expensive with short-circuit.
 * Validates stage order before evaluating anything. */
PoparchStatus poparch_cascade_run(const PoparchStage *stages,
                                  size_t stage_count, PoparchEvalFn eval,
                                  void *ctx, PoparchCascadeResult *result);

/* Export the retained population as emergence-feed nodes/edges.
 * Edges join nodes whose descriptor distance is <= radius (>= 0).
 * Buffers are caller-owned; if either is too small the call fails
 * with POPARCH_ERR_INVALID and writes nothing. The feed record
 * carries counts, the giant-component fraction, and constant gates. */
PoparchStatus poparch_export_emergence(const PoparchArchive *archive,
                                       double radius, PoparchNode *nodes,
                                       size_t node_cap, PoparchEdge *edges,
                                       size_t edge_cap,
                                       PoparchEmergenceFeed *feed);

#endif /* POPULATION_ARCHIVE_H */
