#ifndef EMERGENCE_YIELD_H
#define EMERGENCE_YIELD_H

#include "assembly.h"
#include "emergence_population.h"
#include "emergence_rsi.h"
#include "router.h"

/*
 * Measured production emergence + self-assembly yield (lane AY).
 *
 * One measurement over records the running system actually
 * produced -- the harness assembly store (declared routes,
 * corroboration, observed exchanges) plus learned router rules --
 * reporting side by side, never conflated:
 *
 *   - self-assembly yield: assembly_stats() verbatim (STABLE bonds
 *     with failure rate at most 10%, per mille of all bonds ever
 *     formed; formed/dissolved counts by reason);
 *   - the emergence_rsi density sweep over the real-record
 *     population (emergence_population): continuous score,
 *     threshold twin and shuffled null at the crossover step (or
 *     the final step when the giant fraction never reaches the
 *     gate), plus the largest one-step continuous rise.
 *
 * Candidate only, gates constant: emergence_claimed is always 0.
 * A threshold-twin jump alone is a metric artifact until the
 * continuous score rises and beats its shuffled null; even then
 * the result is only a candidate seed for the ordinary RSI loop
 * (requires_sandbox = 1, requires_heldout = 1, promotes = 0,
 * knowledge_accepted = 0). Nothing here promotes code, accepts
 * knowledge (PROPOSED -> ACCEPTED remains gated on the owner's
 * free-being ruling), executes, or modifies shipped code.
 *
 * Abstention is explicit: fewer than two assembly nodes, or a
 * population whose total derived gain is zero (no bonds, no seed
 * weight -- nothing interacting to measure), returns
 * EMERGENCE_YIELD_ABSTAINED with the assembly yield still filled
 * and every sweep field zeroed, rather than fabricating a score.
 * Invalid records fail closed with *out untouched.
 *
 * Honest limits: node gain is a derived statistic of the record,
 * not measured capability (see emergence_population.h); the
 * continuous score is a defined statistic of the supplied graph.
 * A candidate says only that this bundle crossed the measured
 * gates and is worth proposing through the ordinary loop.
 */

typedef enum {
    EMERGENCE_YIELD_OK = 0,
    EMERGENCE_YIELD_ABSTAINED = 1, /* too little structure; yield only */
    EMERGENCE_YIELD_ERR_INVALID = -1
} EmergenceYieldStatus;

typedef struct {
    /* Self-assembly yield, verbatim from assembly_stats(). */
    AssemblyStats assembly;
    /* Real-record population summary (names map seed ids). */
    EmergencePopulationReport population;
    /* Config actually used, echoed so gates are auditable. */
    EmergenceRsiConfig config;
    int abstained; /* 1 when sweep fields below are zeroed */
    /* Sweep summary at crossover_step, else the final step. */
    int crossover_step; /* -1 when giant never reaches the gate */
    int crossover_density_per_mille; /* -1 when no crossover */
    int giant_fraction_per_mille;
    int continuous_score_per_mille;
    int continuous_delta_per_mille; /* rise into the summary step */
    int threshold_twin_score_per_mille;
    int null_giant_fraction_per_mille;
    int null_continuous_score_per_mille;
    int null_margin_per_mille; /* continuous - null continuous */
    int max_continuous_delta_per_mille;
    int candidate_found; /* seed.status == CANDIDATE_ONLY */
    EmergenceRsiSeed seed; /* NONE unless candidate_found */
    /* Gate flags: constants, not options. */
    int emergence_claimed;  /* always 0 */
    int requires_sandbox;   /* always 1 */
    int requires_heldout;   /* always 1 */
    int promotes;           /* always 0 */
    int knowledge_accepted; /* always 0 */
} EmergenceYieldReport;

/* Pre-registered default gates: 21 density steps, continuous rise
 * at least 50 per mille in the crossover step, margin over the
 * shuffled null at least 25 per mille, giant fraction at least
 * 500 per mille. Fixed before any sweep runs. */
void emergence_yield_default_config(EmergenceRsiConfig* config);

/*
 * Measure. router may be NULL (no route-learning records; that is
 * reported in population.router_records_present, not hidden).
 * config may be NULL for the pre-registered defaults.
 * Returns EMERGENCE_YIELD_OK, EMERGENCE_YIELD_ABSTAINED (report
 * filled, sweep zeroed), or EMERGENCE_YIELD_ERR_INVALID with
 * *out untouched.
 */
int emergence_yield_measure(const Assembly* assembly,
                            const RouterState* router,
                            const EmergenceRsiConfig* config,
                            EmergenceYieldReport* out);

#endif
