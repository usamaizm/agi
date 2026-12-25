#ifndef ASSEMBLY_H
#define ASSEMBLY_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/*
 * Self-assembly dynamics for module structure.
 *
 * Components (nodes) form weak, reversible bonds. A bond starts
 * PROVISIONAL on a single affinity signal and carries no authority:
 * nothing downstream may treat it as structure. It becomes STABLE
 * only on cooperative corroboration -- at least ASSEMBLY_TAU
 * independent evidence classes (the algorithmic tile-assembly
 * threshold tau=2) -- so no single signal, however strong, can
 * stabilize a bond on its own. Successful exchanges strengthen a
 * bond; failures weaken it; bonds below threshold dissolve, and
 * dissolution is normal operation, recorded with its reason.
 * STABLE bonds dissolve only under sustained failure (hysteresis),
 * so structure does not oscillate. Annealing periodically weakens
 * bonds with no recent evidence: stale structure must re-earn
 * stability. Keystone seed nodes anneal slower, never exempt.
 *
 * This governs module structure only. It decides nothing about
 * knowledge acceptance (PROPOSED/ACCEPTED). The harness is the
 * production caller (declared routes + observed exchanges); route
 * learning consuming STABLE bonds only is a later slice.
 *
 * Everything fails closed: unknown node, duplicate bond, invalid
 * evidence class, a seed claim with no seed endpoint, or tick
 * regression are rejected with state untouched.
 */

#define ASSEMBLY_MAX_NODES 128
#define ASSEMBLY_MAX_BONDS 512
#define ASSEMBLY_NAME_MAX 64
#define ASSEMBLY_TAU 2 /* independent classes required for STABLE */
#define ASSEMBLY_STRENGTH_MAX 1000

typedef enum {
    ASSEMBLY_OK = 0,
    ASSEMBLY_ERR_INVALID = -1,   /* NULL, empty/oversize name, self-bond */
    ASSEMBLY_ERR_NOT_FOUND = -2, /* unknown node or bond */
    ASSEMBLY_ERR_DUPLICATE = -3, /* node or bond already present */
    ASSEMBLY_ERR_FULL = -4,      /* node/bond capacity reached */
    ASSEMBLY_ERR_EVIDENCE = -5,  /* invalid or unsubstantiated class */
    ASSEMBLY_ERR_TICK = -6       /* tick regression */
} AssemblyStatus;

/* Independent corroboration classes. Repeating one class never
 * counts twice toward ASSEMBLY_TAU. */
typedef enum {
    ASSEMBLY_EVIDENCE_DESCRIPTOR = 1u << 0, /* TX/RX complementarity */
    ASSEMBLY_EVIDENCE_CAPABILITY = 1u << 1, /* capability complement */
    ASSEMBLY_EVIDENCE_EXCHANGE = 1u << 2,   /* observed successful exchange */
    ASSEMBLY_EVIDENCE_SEED = 1u << 3        /* keystone-seed adjacency */
} AssemblyEvidence;

typedef enum {
    ASSEMBLY_BOND_PROVISIONAL = 0,
    ASSEMBLY_BOND_STABLE = 1,
    ASSEMBLY_BOND_WEAKENING = 2 /* was stable, evidence turned */
} AssemblyBondState;

typedef enum {
    ASSEMBLY_DISSOLVE_NONE = 0,
    ASSEMBLY_DISSOLVE_FAILURE = 1,
    ASSEMBLY_DISSOLVE_STALE = 2
} AssemblyDissolveReason;

typedef struct {
    char name[ASSEMBLY_NAME_MAX];
    bool seed; /* keystone seed: nucleation preference, slower anneal */
} AssemblyNode;

typedef struct {
    char a[ASSEMBLY_NAME_MAX]; /* canonical order: a < b */
    char b[ASSEMBLY_NAME_MAX];
    int strength; /* 0..ASSEMBLY_STRENGTH_MAX milli-strength */
    AssemblyBondState state;
    unsigned evidence_mask; /* AssemblyEvidence classes seen */
    unsigned successes;
    unsigned failures;
    unsigned failures_since_stable;
    uint64_t formed_tick;
    uint64_t last_evidence_tick;
} AssemblyBond;

typedef struct {
    char a[ASSEMBLY_NAME_MAX];
    char b[ASSEMBLY_NAME_MAX];
    AssemblyDissolveReason reason;
    uint64_t tick;
} AssemblyDissolution;

typedef struct {
    size_t nodes;
    size_t seeds;
    size_t provisional;
    size_t stable;
    size_t weakening;
    unsigned long formed;    /* total bonds ever formed */
    unsigned long dissolved; /* total bonds dissolved */
    unsigned long dissolved_failure;
    unsigned long dissolved_stale;
    /* Yield: STABLE bonds with failure rate at most 10%, per mille
     * of all bonds ever formed. Exact integer arithmetic; 0 when
     * nothing has formed. */
    unsigned yield_per_mille;
} AssemblyStats;

typedef struct {
    AssemblyNode nodes[ASSEMBLY_MAX_NODES];
    size_t node_count;
    AssemblyBond bonds[ASSEMBLY_MAX_BONDS];
    size_t bond_count;
    AssemblyDissolution dissolutions[ASSEMBLY_MAX_BONDS];
    size_t dissolution_count; /* ring of the most recent records */
    unsigned long formed;
    unsigned long dissolved_failure;
    unsigned long dissolved_stale;
    uint64_t last_tick;
    bool tick_seen;
} Assembly;

int assembly_init(Assembly* assembly);

/* Register a component. Duplicate names are rejected. */
int assembly_add_node(Assembly* assembly, const char* name, bool seed);

/*
 * Form a PROVISIONAL bond on one affinity signal (DESCRIPTOR or
 * CAPABILITY). Provisional bonds carry no authority. A bond
 * touching a seed starts stronger (nucleation preference) but is
 * still provisional: seed adjacency alone never stabilizes.
 */
int assembly_propose(Assembly* assembly, const char* a, const char* b,
                     AssemblyEvidence evidence, uint64_t tick);

/*
 * Add one corroboration class to an existing bond. When the count
 * of independent classes reaches ASSEMBLY_TAU the bond becomes
 * STABLE. A SEED claim requires a seed endpoint. Repeating a class
 * already present is recorded as evidence (refreshes staleness)
 * but does not advance the class count.
 */
int assembly_corroborate(Assembly* assembly, const char* a, const char* b,
                         AssemblyEvidence evidence, uint64_t tick);

/*
 * Record an observed exchange outcome. Success strengthens the
 * bond and contributes the EXCHANGE class; failure weakens it.
 * Provisional bonds dissolve quickly under failure; STABLE bonds
 * weaken first and dissolve only after sustained failure
 * (hysteresis). Dissolution is recorded with its reason.
 */
int assembly_record_exchange(Assembly* assembly, const char* a, const char* b,
                             bool success, uint64_t tick);

/*
 * Anneal: weaken every bond whose last evidence is older than
 * stale_after ticks. Seed-adjacent bonds weaken at half rate.
 * Bonds weakened to nothing dissolve as STALE. Returns the number
 * of bonds weakened, or a negative AssemblyStatus.
 */
int assembly_anneal(Assembly* assembly, uint64_t tick, uint64_t stale_after);

/* Copy out a bond (either name order), or ASSEMBLY_ERR_NOT_FOUND. */
int assembly_bond(const Assembly* assembly, const char* a, const char* b,
                  AssemblyBond* out);

/* True only for STABLE bonds: the sole bonds downstream may treat
 * as structure. Provisional and weakening bonds have no authority. */
bool assembly_bond_authoritative(const Assembly* assembly, const char* a,
                                 const char* b);

void assembly_stats(const Assembly* assembly, AssemblyStats* out);

/* Copy out dissolution record i (0 = oldest retained). */
int assembly_dissolution(const Assembly* assembly, size_t i,
                         AssemblyDissolution* out);

#endif
