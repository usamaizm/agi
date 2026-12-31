#ifndef EMERGENCE_POPULATION_H
#define EMERGENCE_POPULATION_H

#include <stddef.h>

#include "assembly.h"
#include "emergence_rsi.h"
#include "router.h"

/*
 * Real-record population for emergence-driven RSI seeding.
 *
 * emergence_rsi measures percolation over a caller-supplied
 * population; until now that population was synthetic. This builder
 * populates it from records the running system actually produced:
 *
 *   - nodes: the assembly store's registered components (declared
 *     route endpoints plus adopted stock nodes, fed by the harness),
 *     id = index + 1, names retained in the report for mapping a
 *     candidate seed's member ids back to modules;
 *   - edges: assembly bonds. Activation threshold is derived from
 *     the bond record: stronger, STABLE, multiply-corroborated
 *     bonds activate earlier in the density sweep; WEAKENING bonds
 *     activate later. PROVISIONAL bonds are included as weak
 *     interactions only -- inclusion confers no authority, exactly
 *     as in assembly itself;
 *   - route learning: learned, allowed router rules between two
 *     assembly nodes either add an interaction edge (threshold
 *     falls as the declaration refcount rises) or strengthen an
 *     existing bond edge (threshold lowered). Denied, advisory,
 *     explicit-policy and unknown-endpoint rules are skipped and
 *     counted, never silently turned into structure.
 *
 * Node gain is a derived statistic of the record (stable degree,
 * provisional degree, observed exchange successes, seed status),
 * capped per mille. It is NOT measured capability and must not be
 * quoted as such; it only weights the sweep's continuous score.
 *
 * Candidate only, gates constant: the report always carries
 * requires_sandbox = 1, requires_heldout = 1, promotes = 0 and
 * knowledge_accepted = 0, matching the emergence_rsi seed record.
 * Building a population proposes nothing, promotes nothing, and
 * accepts no knowledge (PROPOSED -> ACCEPTED remains gated on the
 * owner's free-being ruling). A sweep candidate over this
 * population is a seed for the ordinary RSI loop, no exemptions.
 *
 * Fail-closed: NULL inputs, out-of-range counts, duplicate node
 * names, unknown bond endpoints, invalid bond strength/state or
 * invalid router rule counts are rejected with outputs untouched
 * (the population is built in a temporary and assigned on success).
 * The router argument may be NULL, meaning no route-learning
 * records are available; that is reported, not hidden.
 */

typedef enum {
    EMERGENCE_POP_OK = 0,
    EMERGENCE_POP_ERR_INVALID = -1,   /* NULL, bad counts/records */
    EMERGENCE_POP_ERR_NOT_FOUND = -2, /* bond endpoint not a node */
    EMERGENCE_POP_ERR_DUPLICATE = -3, /* duplicate node name/edge */
    EMERGENCE_POP_ERR_FULL = -4       /* population capacity reached */
} EmergencePopulationStatus;

typedef struct {
    size_t nodes;
    size_t bond_edges;
    size_t stable_bonds;
    size_t provisional_bonds;
    size_t weakening_bonds;
    size_t route_edges_added;
    size_t route_edges_strengthened;
    size_t routes_skipped_policy;  /* denied/advisory/not learned */
    size_t routes_skipped_unknown; /* endpoint not an assembly node */
    size_t routes_skipped_self;    /* source == target */
    int router_records_present;    /* 0 when router was NULL */
    int total_gain_per_mille;
    /* Gate flags: constants, not options. */
    int requires_sandbox;   /* always 1 */
    int requires_heldout;   /* always 1 */
    int promotes;           /* always 0 */
    int knowledge_accepted; /* always 0 */
    /* id = index + 1 -> module name, for seed member mapping. */
    char names[EMERGENCE_RSI_MAX_NODES][ASSEMBLY_NAME_MAX];
} EmergencePopulationReport;

/*
 * Build an emergence_rsi population from assembly + route-learning
 * records. On success *population and *report are fully written;
 * on failure both are untouched. Requires at least two assembly
 * nodes (a single node is trivially its own giant component).
 */
int emergence_population_build(const Assembly* assembly,
                               const RouterState* router,
                               EmergenceRsi* population,
                               EmergencePopulationReport* report);

/* Module name for a population id, or NULL when out of range. */
const char* emergence_population_name(
    const EmergencePopulationReport* report, int id);

#endif
