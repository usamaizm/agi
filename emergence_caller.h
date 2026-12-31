#ifndef EMERGENCE_CALLER_H
#define EMERGENCE_CALLER_H

#include "emergence_rsi.h"
#include "rsi_loop.h"

#include <stddef.h>

/*
 * Emergence seed -> RSI loop caller.
 *
 * Converts one candidate-only EmergenceRsiSeed (emergence_rsi.h)
 * into one ordinary RSI-loop proposal (rsi_loop.h). This is the
 * wiring the seeding slice deliberately left out: emergence
 * proposes, gates dispose.
 *
 * What conversion does:
 *   - validates the seed fail-closed (candidate status, constant
 *     gate flags, per-mille ranges, margin arithmetic, member ids
 *     positive and strictly increasing);
 *   - derives a canonical candidate digest: SHA-256 over a fixed
 *     text encoding of target, member ids and the measured sweep
 *     quantities, so the same seed always yields the same digest
 *     and any change to members or measurements changes it;
 *   - enforces a bounded seeding budget fixed at init: at most
 *     that many proposals may ever be seeded through this caller;
 *   - rejects a seed whose digest already exists in the loop
 *     (no duplicate proposals, no budget spent);
 *   - registers the proposal with rsi_loop_propose under a
 *     caller-supplied pre-registered bar whose
 *     require_sandbox_pass must be 1.
 *
 * What conversion never does: promote, evaluate, sandbox, accept
 * knowledge, or modify code. The proposal lands at
 * RSI_STAGE_PROPOSED and must pass the sandbox and held-out gates
 * like any other; the gate flags in the result record are
 * constants (requires_sandbox=1, requires_heldout=1, promotes=0,
 * knowledge_accepted=0). Knowledge promotion remains gated on the
 * owner's free-being ruling.
 *
 * Honest limits: the digest binds the seed record, not any real
 * candidate code -- there is no bundle implementation behind the
 * member ids yet, so a sandbox record for this proposal can only
 * be meaningful once a caller supplies an actual candidate whose
 * digest matches. Member ids and measurements are caller-asserted
 * inputs from the sweep, not verified capability.
 */

#define EMERGENCE_CALLER_MAX_BUDGET RSI_LOOP_MAX_PROPOSALS
#define EMERGENCE_CALLER_DIGEST_HEX 65 /* 64 hex chars + NUL */

typedef enum {
    EMERGENCE_CALLER_OK = 0,
    EMERGENCE_CALLER_ERR_INVALID = -1,    /* NULL/bad seed/bar/parent */
    EMERGENCE_CALLER_ERR_NO_CANDIDATE = -2, /* seed status NONE */
    EMERGENCE_CALLER_ERR_BUDGET = -3,     /* seeding budget exhausted */
    EMERGENCE_CALLER_ERR_DUPLICATE = -4,  /* digest already proposed */
    EMERGENCE_CALLER_ERR_LOOP = -5        /* rsi_loop refused proposal */
} EmergenceCallerStatus;

typedef struct {
    int budget_total; /* 1..EMERGENCE_CALLER_MAX_BUDGET, fixed at init */
    int budget_used;
    unsigned long seeded;
    unsigned long rejected_invalid;
    unsigned long rejected_no_candidate;
    unsigned long rejected_budget;
    unsigned long rejected_duplicate;
    unsigned long rejected_loop;
    int last_proposal_id; /* 0 until first seed lands */
    char last_digest[EMERGENCE_CALLER_DIGEST_HEX];
} EmergenceCaller;

typedef struct {
    int proposal_id;
    char candidate_digest[EMERGENCE_CALLER_DIGEST_HEX];
    char target[RSI_LOOP_TARGET_MAX];
    size_t member_count;
    int budget_remaining;
    int requires_sandbox;   /* always 1 */
    int requires_heldout;   /* always 1 */
    int promotes;           /* always 0 */
    int knowledge_accepted; /* always 0 */
} EmergenceCallerResult;

/* Fix the seeding budget. Re-init resets counters and budget. */
int emergence_caller_init(EmergenceCaller* caller, int budget);

/*
 * Canonical digest of a candidate seed, hex SHA-256. Pure: same
 * seed, same digest, no state touched. Fail-closed on a
 * non-candidate or malformed seed, *out untouched.
 */
int emergence_caller_seed_digest(const EmergenceRsiSeed* seed,
                                 char out[EMERGENCE_CALLER_DIGEST_HEX]);

/*
 * Convert a candidate seed into an RSI-loop proposal.
 * parent_id follows rsi_loop rules (0 = root). bar is the
 * pre-registered promotion bar; require_sandbox_pass must be 1,
 * anything else is rejected rather than silently rewritten.
 * On success *out is fully written and the proposal is at
 * RSI_STAGE_PROPOSED. On any failure the loop is untouched, no
 * budget is spent, *out is untouched, and exactly one rejection
 * counter increments.
 */
int emergence_caller_seed_proposal(EmergenceCaller* caller, RsiLoop* loop,
                                   int parent_id,
                                   const EmergenceRsiSeed* seed,
                                   const RsiBar* bar,
                                   EmergenceCallerResult* out);

int emergence_caller_budget_remaining(const EmergenceCaller* caller);

#endif
