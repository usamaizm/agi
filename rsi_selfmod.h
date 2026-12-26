#ifndef RSI_SELFMOD_H
#define RSI_SELFMOD_H

/* RSI self-modification execution slice (lane AR).
 *
 * Applies a promoted RSI proposal to a bounded in-process
 * self-image: a table of named integer slots (runtime parameters /
 * behaviour knobs). This is the first slice where promotion changes
 * live state instead of only recording a decision:
 *
 *   candidate changes -> canonical digest -> rsi_loop proposal
 *     -> sandbox + held-out evaluation -> promote
 *     -> rsi_selfmod_apply (snapshot taken, slots changed)
 *     -> rsi_selfmod_rollback (loop rollback + exact restore)
 *
 * Invariants, fail-closed throughout:
 *  - A candidate is a sorted, duplicate-free set of slot changes;
 *    its digest is computed here (FNV-1a 64 over the canonical
 *    encoding), never caller-asserted, so the evaluated candidate
 *    and the applied candidate are the same bytes.
 *  - Apply requires the proposal to be PROMOTED in the loop and
 *    the candidate digest to match the proposal exactly. Anything
 *    else leaves the image untouched.
 *  - Protected slots (promotion bar, ledger, safety limits as
 *    registered by the owner) can never be changed by a candidate,
 *    including a recursive candidate targeting this machinery.
 *  - One active modification at a time; its pre-apply snapshot is
 *    retained so rollback restores exact prior values.
 *  - Generation increments on every apply and rollback, so stale
 *    readers can detect that the self-image changed under them.
 *
 * Honest limits: this modifies bounded runtime parameters in
 * memory, not source code or the running binary; there is no
 * persistence, no production caller yet, and knowledge promotion
 * (PROPOSED -> ACCEPTED) is not decided here.
 */

#include <stdint.h>

#include "rsi_loop.h"

#define RSI_SELF_MOD_MAX_SLOTS 32
#define RSI_SELF_MOD_MAX_CHANGES 16
#define RSI_SELF_MOD_NAME_MAX 32
#define RSI_SELF_MOD_DIGEST_HEX 17 /* 16 hex digits + NUL */

typedef struct {
    char name[RSI_SELF_MOD_NAME_MAX];
    int64_t value;
    int is_protected;
} RsiSelfModSlot;

typedef struct {
    char name[RSI_SELF_MOD_NAME_MAX];
    int64_t new_value;
} RsiSelfModChange;

typedef struct {
    RsiSelfModSlot slots[RSI_SELF_MOD_MAX_SLOTS];
    int slot_count;
    unsigned long generation;
    int active_proposal_id; /* 0 = no active modification */
    RsiSelfModSlot snapshot[RSI_SELF_MOD_MAX_SLOTS];
    int snapshot_count;
    unsigned long applied_count;
    unsigned long rolled_back_count;
    unsigned long rejected_count;
} RsiSelfMod;

void rsi_selfmod_init(RsiSelfMod* self);

/* Register a slot. Duplicate/invalid/full rejects untouched. */
int rsi_selfmod_add_slot(RsiSelfMod* self, const char* name,
                         int64_t value, int is_protected);

/* Read a slot by name. -1 if unknown (out untouched). */
int rsi_selfmod_get(const RsiSelfMod* self, const char* name,
                    int64_t* out);

/* Canonical digest of a candidate change set. Changes must be
 * sorted by name, duplicate-free, 1..MAX_CHANGES. -1 invalid. */
int rsi_selfmod_candidate_digest(const RsiSelfModChange* changes,
                                 int change_count,
                                 char out[RSI_SELF_MOD_DIGEST_HEX]);

/* Validate a candidate against this image (slots exist, none
 * protected, at least one value actually differs) and open an
 * rsi_loop proposal bound to its computed digest. Returns the
 * proposal id, or -1 with loop and image untouched. */
int rsi_selfmod_propose(RsiSelfMod* self, RsiLoop* loop, int parent_id,
                        const char* target,
                        const RsiSelfModChange* changes,
                        int change_count, const RsiBar* bar);

/* Apply a PROMOTED proposal's candidate. Snapshot first, then
 * change slots, generation++. -1 leaves everything untouched. */
int rsi_selfmod_apply(RsiSelfMod* self, RsiLoop* loop, int proposal_id,
                      const RsiSelfModChange* changes, int change_count);

/* Roll back the active modification: records the loop rollback
 * and restores the exact snapshot, generation++. -1 if no active
 * modification or the id does not match it. */
int rsi_selfmod_rollback(RsiSelfMod* self, RsiLoop* loop,
                         int proposal_id);

#endif
