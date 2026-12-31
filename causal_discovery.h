#ifndef CAUSAL_DISCOVERY_H
#define CAUSAL_DISCOVERY_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/*
 * Causal discovery slice 1: bounded causal-graph learning from binary
 * observations, with intervention kept distinct from observation.
 *
 * Method (deliberately small and auditable):
 *   1. Skeleton: an unordered pair is associated when, in observational
 *      samples only, P(j=1|i=1) - P(j=1|i=0) clears a pre-registered
 *      effect floor with enough support on both sides.
 *   2. Separation: the pair is removed when conditioning on one third
 *      variable makes the effect vanish in both strata (order-1
 *      conditional independence, PC-lite). The separator is recorded.
 *   3. Orientation, observational: v-structures (i - k - j with i,j
 *      non-adjacent and k not the recorded separator) propose i->k<-j.
 *      Association alone never orients an edge.
 *   4. Intervention: do(i=1) vs do(i=0) samples estimate the effect of
 *      setting i on j. A clearing effect proposes a directed edge even
 *      without observational association; a null effect with enough
 *      support refutes an observational edge (latent confounding made
 *      visible). Interventional evidence outranks observational.
 *
 * Epistemic discipline: every emitted edge is PROPOSED. There is no
 * accept/promote API in this module and no ACCEPTED status value;
 * promotion is the system's own later decision under its own rules,
 * never a side effect of discovery. Refuted pairs are counted in the
 * report, not emitted as edges.
 *
 * Honest limits: binary variables only, order-1 conditioning only,
 * faithfulness and no-selection-bias assumed, latent confounders can
 * still fool the observational skeleton (that is what interventions
 * are for), no counterfactuals, no production caller yet. Everything
 * fails closed: invalid input, insufficient support (counted as
 * abstention, never as independence), and undersized output buffers
 * are rejected with outputs untouched.
 */

#define CAUSAL_MAX_VARS 16
#define CAUSAL_MAX_SAMPLES 4096
#define CAUSAL_MAX_EDGES 120 /* 16 choose 2 */
#define CAUSAL_NAME_MAX 32
#define CAUSAL_NO_TARGET 255 /* observational regime marker */

typedef enum {
    CAUSAL_OK = 0,
    CAUSAL_ERR_INVALID = -1,
    CAUSAL_ERR_RANGE = -2,
    CAUSAL_ERR_FULL = -3,
    CAUSAL_ERR_DUPLICATE = -4
} CausalStatus;

/* The only knowledge status discovery may emit. */
typedef enum {
    CAUSAL_EDGE_PROPOSED = 1
} CausalEdgeStatus;

typedef enum {
    CAUSAL_REGIME_OBSERVE = 0,
    CAUSAL_REGIME_INTERVENE = 1
} CausalRegime;

typedef enum {
    CAUSAL_EVIDENCE_ASSOCIATION = 1,   /* undirected, observational */
    CAUSAL_EVIDENCE_V_STRUCTURE = 2,   /* directed, observational */
    CAUSAL_EVIDENCE_INTERVENTION = 3   /* directed, do() contrast */
} CausalEvidence;

typedef struct {
    char name[CAUSAL_NAME_MAX];
} CausalVariable;

typedef struct {
    uint32_t mask;      /* bit i = value of variable i */
    uint8_t regime;     /* CausalRegime */
    uint8_t target;     /* intervened variable, or CAUSAL_NO_TARGET */
} CausalSample;

typedef struct {
    size_t var_count;
    size_t sample_count;
    CausalVariable vars[CAUSAL_MAX_VARS];
    CausalSample samples[CAUSAL_MAX_SAMPLES];
} CausalData;

typedef struct {
    /* Minimum |P(j=1|i=1)-P(j=1|i=0)|, per mille, to call association
     * or an interventional effect. Also the ceiling under which a
     * conditional/interventional effect counts as vanished. */
    int min_effect_permille;
    size_t min_cell;    /* min observational samples per i side */
    size_t min_stratum; /* min samples per conditioning stratum side */
    size_t min_arm;     /* min samples per do(i=0) / do(i=1) arm */
} CausalConfig;

typedef struct {
    uint8_t from; /* directed: cause; undirected: lower index */
    uint8_t to;   /* directed: effect; undirected: higher index */
    bool directed;
    bool conflict; /* orientation would close a directed cycle */
    CausalEdgeStatus status;     /* always CAUSAL_EDGE_PROPOSED */
    CausalEvidence evidence;
    int effect_permille; /* signed for directed, |.| for undirected */
    size_t support;      /* samples behind the deciding contrast */
    int separator;       /* separating variable for non-edges is in
                            the report only; here -1, or the collider
                            for v-structure edges */
} CausalEdge;

typedef struct {
    size_t observational_samples;
    size_t interventional_samples;
    size_t pairs_tested;
    size_t pairs_abstained;  /* insufficient support: no verdict */
    size_t pairs_separated;  /* association explained by a third var */
    size_t edges_proposed;
    size_t edges_directed;
    size_t edges_undirected;
    size_t edges_conflicted;
    size_t refuted_by_intervention;
} CausalReport;

void causal_data_init(CausalData* data);
int causal_add_variable(CausalData* data, const char* name, size_t* id_out);

/* Record one sample. OBSERVE requires target == CAUSAL_NO_TARGET;
 * INTERVENE requires target < var_count (the mask carries the value
 * the variable was set to). Mask bits at/above var_count are invalid. */
int causal_record(CausalData* data, uint32_t mask, CausalRegime regime,
                  uint8_t target);

/* Discover the proposed graph. Edges are sorted by (from, to).
 * If cap is too small, CAUSAL_ERR_FULL and out/report are untouched. */
int causal_discover(const CausalData* data, const CausalConfig* config,
                    CausalEdge* out, size_t cap, CausalReport* report);

#endif
