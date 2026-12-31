#ifndef EMERGENCE_PROBE_H
#define EMERGENCE_PROBE_H

#include <stdint.h>
#include <stdio.h>

/* Emergence probe (knowledge-percolation sweep).
 *
 * Offline measurement infrastructure beside node_bus / platonic /
 * rsi_loop; not a registered module and no production caller yet.
 * It generates a synthetic ACCEPTED `causes` graph at varying edge
 * densities, runs reasoning_consult_chain() span queries, and reports
 * continuous metrics (mean chain strength, abstention counted) next
 * to the threshold-style found rate, plus a shuffled-label null with
 * the identical edge count at every density (Schaeffer control:
 * never read emergence off a discontinuous metric alone).
 *
 * A detected crossover is reported as a CANDIDATE only. This probe
 * cannot establish emergence, weak or strong; it can only say where
 * the continuous curve bends hardest and whether that bend exceeds
 * the shuffled null by a pre-registered margin.
 *
 * WARNING: the probe owns the in-memory assertion store while it
 * runs (kg_cleanup/kg_init per replicate) and leaves it empty.
 * Never call it against a live store. Synthetic assertions are
 * written ACCEPTED as fixture ground truth; no taught/PROPOSED
 * knowledge is read, promoted, or decided here.
 */

#define EMERGENCE_PROBE_MAX_POINTS 64
#define EMERGENCE_PROBE_MAX_NODES 256
#define EMERGENCE_PROBE_MIN_QUERIES_PER_POINT 30

typedef struct {
    uint64_t seed;
    int node_count;        /* 16..256 */
    int density_steps;     /* 3..64, evenly spaced min..max */
    double min_density;    /* 0 <= min < max <= 1 */
    double max_density;
    int replicates;        /* 1..32, nested coupling across densities */
    int query_span;        /* 2..32, > max_jump (multi-hop queries) */
    int max_jump;          /* 1..8, latent edge lengths 1..max_jump */
    float confidence;      /* (0,1], per synthetic hop */
    /* Pre-registered candidate bar, fixed before the run. */
    double candidate_min_derivative; /* mean-strength gain per density */
    double candidate_min_excess;     /* mean strength above null */
} EmergenceProbeConfig;

typedef struct {
    double density;
    int edge_count;        /* per replicate, identical for null */
    int query_count;       /* replicates x span queries */
    int found;
    int abstained;
    double found_rate;          /* threshold-style metric */
    double abstention_rate;     /* counted, never hidden */
    double mean_strength;       /* continuous twin: 0 when abstained */
    double mean_found_strength; /* continuous, found queries only */
    double mean_hops_found;
    double null_found_rate;
    double null_abstention_rate;
    double null_mean_strength;
    double excess_mean_strength; /* mean_strength - null_mean_strength */
} EmergenceProbePoint;

typedef struct {
    EmergenceProbePoint points[EMERGENCE_PROBE_MAX_POINTS];
    int point_count;
    int crossover_index;      /* point of max derivative, -1 if none */
    double crossover_density;
    double max_derivative;
    int candidate; /* 1 only if pre-registered bar met; not a claim */
} EmergenceProbeResult;

EmergenceProbeConfig emergence_probe_default_config(void);

/* Returns 0 on success, -1 on bad config / insufficient samples /
 * store failure. On failure *out is zeroed. Deterministic in seed. */
int emergence_probe_run(const EmergenceProbeConfig* config,
                        EmergenceProbeResult* out);

/* CSV: one header row + one row per point. 0 / -1. */
int emergence_probe_write_csv(const EmergenceProbeResult* result, FILE* out);

#endif
