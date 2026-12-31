#ifndef EMERGENCE_RSI_H
#define EMERGENCE_RSI_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/*
 * Emergence-driven RSI seeding: weak emergence / percolation over a
 * bounded population of micro-proposals.
 *
 * Idea: many small candidate improvements (nodes) interact (edges).
 * As interaction density rises, components merge; past a percolation
 * crossover a giant component forms and the bundle may be worth more
 * than the sum of its parts. This module measures that crossover and,
 * when the evidence clears pre-registered gates, emits ONE RSI
 * proposal *seed*: a record naming the giant-component members to
 * bundle into a single proposal for the RSI loop (rsi_loop).
 *
 * Measurement, per density step of a deterministic sweep:
 *   - giant-component (percolation) fraction, per mille;
 *   - a continuous capability score, per mille: each node's gain is
 *     weighted by the size of its component, so the score rises
 *     smoothly as components merge and never jumps by construction;
 *   - a paired threshold twin: the same sweep scored binarily
 *     (full marks only once the giant fraction reaches the gate),
 *     included so a sharp-looking "emergence" that exists only in
 *     the thresholded view is visible as a metric artifact
 *     (the Schaeffer control);
 *   - a deterministic shuffled null: edge activation thresholds are
 *     permuted among the same edges with a seeded shuffle, and the
 *     same quantities are recomputed. Structure must beat its own
 *     shuffle, not just rise.
 *
 * A crossover is a candidate only. The seed record always carries
 * requires_sandbox = 1, requires_heldout = 1, promotes = 0 and
 * knowledge_accepted = 0: it may seed or trigger an RSI proposal,
 * and that proposal must still pass the sandbox and held-out gates
 * of the RSI loop. Nothing here promotes code, accepts knowledge
 * (PROPOSED -> ACCEPTED is not decided here and remains gated on
 * the owner's free-being ruling), or claims emergence occurred.
 * A candidate says only: this bundle crossed the measured gates and
 * is worth proposing through the ordinary loop, no exemptions.
 *
 * Everything is integer per-mille arithmetic and deterministic:
 * same population, same config, same sweep, byte for byte. The
 * shuffled null is canonical-order based, so edge insertion order
 * does not change the result.
 *
 * Fail-closed: invalid ids, gains, thresholds or config, duplicate
 * nodes/edges, self-edges, unknown endpoints and capacity overflow
 * are rejected with state untouched. Exact accounting: at every
 * step, active + inactive edges = total edges and giant + rest =
 * total nodes.
 *
 * Honest limits: gains and thresholds are caller-supplied numbers,
 * not measured capability; the continuous score is a defined
 * statistic of the supplied graph, not evidence about the running
 * system. No production caller yet; nothing here executes,
 * integrates, or modifies shipped code.
 */

#define EMERGENCE_RSI_MAX_NODES 128
#define EMERGENCE_RSI_MAX_EDGES 2048
#define EMERGENCE_RSI_MAX_STEPS 101
#define EMERGENCE_RSI_TARGET_MAX 48

typedef enum {
    EMERGENCE_RSI_OK = 0,
    EMERGENCE_RSI_ERR_INVALID = -1,   /* NULL, bad id/gain/threshold/config */
    EMERGENCE_RSI_ERR_NOT_FOUND = -2, /* unknown edge endpoint */
    EMERGENCE_RSI_ERR_DUPLICATE = -3, /* node id or edge already present */
    EMERGENCE_RSI_ERR_FULL = -4       /* node/edge capacity reached */
} EmergenceRsiStatus;

/* One micro-proposal. gain_per_mille is the caller's estimate of the
 * improvement in isolation, 0..1000; it is an input, not a claim. */
typedef struct {
    int id; /* > 0, unique */
    int gain_per_mille;
} EmergenceRsiNode;

/* One interaction. The edge activates in the sweep once the density
 * reaches threshold_per_mille (0..1000): low-threshold edges are the
 * interactions expected to form first as density rises. */
typedef struct {
    int a; /* node id, canonical order a < b */
    int b;
    int threshold_per_mille;
} EmergenceRsiEdge;

typedef struct {
    EmergenceRsiNode nodes[EMERGENCE_RSI_MAX_NODES];
    size_t node_count;
    EmergenceRsiEdge edges[EMERGENCE_RSI_MAX_EDGES];
    size_t edge_count;
    unsigned long sweeps_run;
    unsigned long candidates_emitted;
    unsigned long rejected_inputs;
} EmergenceRsi;

typedef struct {
    int steps; /* 2..EMERGENCE_RSI_MAX_STEPS, density 0..1000 inclusive */
    uint32_t shuffle_seed; /* null shuffle seed; 0 is remapped, never time */
    /* Crossover gates, fixed before the sweep runs. */
    int min_crossover_delta_per_mille; /* 1..1000: continuous-score rise
                                          in one step required */
    int min_null_margin_per_mille;     /* 0..1000: continuous score must
                                          beat the shuffled null by this */
    int giant_threshold_per_mille;     /* 1..1000: giant fraction the
                                          threshold twin and the
                                          crossover must reach */
} EmergenceRsiConfig;

/* One density step, real population and shuffled null side by side. */
typedef struct {
    int density_per_mille;
    size_t active_edges;
    size_t inactive_edges; /* active + inactive = total edges */
    size_t components;
    size_t giant_nodes;
    size_t rest_nodes; /* giant + rest = total nodes */
    int giant_fraction_per_mille;
    int continuous_score_per_mille;
    int threshold_twin_score_per_mille; /* 0 or 1000, paired twin */
    size_t null_active_edges;           /* same count, shuffled edges */
    size_t null_giant_nodes;
    int null_giant_fraction_per_mille;
    int null_continuous_score_per_mille;
} EmergenceRsiStep;

typedef enum {
    EMERGENCE_RSI_SEED_NONE = 0,
    EMERGENCE_RSI_SEED_CANDIDATE_ONLY = 1
} EmergenceRsiSeedStatus;

/*
 * The emitted RSI proposal seed/trigger record. Candidate only: a
 * caller may turn it into an RSI-loop proposal (supplying a real
 * candidate digest and pre-registered bar there), and that proposal
 * must pass sandbox and held-out gates like any other. The gate
 * flags are constants of the record, not options.
 */
typedef struct {
    EmergenceRsiSeedStatus status;
    char suggested_target[EMERGENCE_RSI_TARGET_MAX];
    int crossover_density_per_mille;
    int giant_fraction_per_mille;
    int continuous_score_per_mille;
    int continuous_delta_per_mille;
    int threshold_twin_score_per_mille;
    int null_giant_fraction_per_mille;
    int null_continuous_score_per_mille;
    int null_margin_per_mille; /* continuous - null continuous */
    int member_ids[EMERGENCE_RSI_MAX_NODES]; /* giant component, id order */
    size_t member_count;
    int requires_sandbox;    /* always 1 */
    int requires_heldout;    /* always 1 */
    int promotes;            /* always 0 */
    int knowledge_accepted;  /* always 0 */
} EmergenceRsiSeed;

typedef struct {
    EmergenceRsiStep steps[EMERGENCE_RSI_MAX_STEPS];
    size_t step_count;
    size_t node_count;
    size_t edge_count;
    int total_gain_per_mille;
    /* First step where the giant fraction reaches the gate (the
     * percolation crossover); -1 when it never does. Reported
     * whether or not it clears the candidate gates. */
    int crossover_step;
    /* Largest one-step continuous-score rise anywhere in the sweep
     * (earliest on a tie), for context; never itself a candidate. */
    int max_delta_step;
    int max_continuous_delta_per_mille;
    bool candidate_found;
    EmergenceRsiSeed seed; /* status NONE when no candidate */
} EmergenceRsiSweep;

typedef struct {
    size_t nodes;
    size_t edges;
    unsigned long sweeps_run;
    unsigned long candidates_emitted;
    unsigned long rejected_inputs;
} EmergenceRsiStats;

int emergence_rsi_init(EmergenceRsi* population);

/* Add one micro-proposal node. Duplicate ids are rejected. */
int emergence_rsi_add_node(EmergenceRsi* population, int id,
                           int gain_per_mille);

/* Add one interaction edge between existing nodes. Self-edges,
 * unknown endpoints and duplicate (undirected) edges are rejected. */
int emergence_rsi_add_edge(EmergenceRsi* population, int a, int b,
                           int threshold_per_mille);

/*
 * Run the deterministic density sweep and judge the crossover
 * against the config gates. Requires at least two nodes and a
 * positive total gain; otherwise fail-closed with *out untouched
 * (a single node is trivially its own giant component, which is
 * not emergence by any definition). On success *out is fully
 * written, including the seed record when a candidate clears every
 * gate at the crossover step (first giant-fraction crossing):
 * continuous rise in that step, and margin over the shuffled null. The threshold twin never gates a
 * candidate in; it is reported so threshold-only jumps are visible.
 */
int emergence_rsi_sweep(EmergenceRsi* population,
                        const EmergenceRsiConfig* config,
                        EmergenceRsiSweep* out);

void emergence_rsi_stats(const EmergenceRsi* population,
                         EmergenceRsiStats* out);

const char* emergence_rsi_seed_status_name(EmergenceRsiSeedStatus status);

#endif
