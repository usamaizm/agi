#ifndef LANE_LEDGER_H
#define LANE_LEDGER_H

/* Lane ledger (AAA slice): the continuation registry.
 *
 * Infrastructure beside node_bus, not a registered stock module and
 * with no production caller yet. The lane map (A1-Z1, then AA-AZ,
 * then AAA-ZZZ, then AAAA and beyond) is only useful if it cannot
 * lie: a lane must not be claimable as done without evidence, a
 * blocked-owner lane must not jump straight to done, and "complete"
 * must never be claimable for a tier that is not fully enumerated.
 * This module machine-checks those rules; it decides nothing about
 * which lanes exist or what their topics should be.
 *
 * Canonical lane IDs:
 *   tier 1: one letter + "1"        (A1 .. Z1, the original map)
 *   tier n>=2: n letters            (AA .. ZZ, AAA .. ZZZ, AAAA ..)
 * Ordering is by tier, then lexicographic within the tier, so
 * Z1 < AA < AZ < BA < ZZ < AAA < ZZZ < AAAA. Note AZ is not the end
 * of tier 2 and ZZ is not the end of anything: there is always a
 * successor until the hard width bound, where successor fails
 * closed instead of wrapping.
 *
 * Status transitions are fail-closed and append-only recorded:
 *   MISSING -> RUNNING | BLOCKED_OWNER
 *   PARTIAL -> RUNNING | STAGED | BLOCKED_OWNER
 *   RUNNING -> STAGED | PARTIAL | BLOCKED_OWNER | MISSING
 *   STAGED  -> DONE | RUNNING
 *   BLOCKED_OWNER -> RUNNING   (only with a recorded owner ruling)
 *   DONE    -> (terminal; reopening history is not an API)
 * STAGED and DONE require non-empty evidence. A blocked-owner lane
 * can never transition directly to DONE, ruling or not: it must go
 * back through RUNNING and STAGED like every other lane.
 *
 * Honest limits: evidence strings are caller-asserted; this module
 * checks presence and transition legality, not evidence truth. It
 * builds nothing, merges nothing, and promotes no knowledge.
 */

#include <stddef.h>
#include <stdint.h>

#define LANE_LEDGER_MAX_ID 8        /* letters; tier 1 adds the "1" */
#define LANE_LEDGER_ID_BUF 10       /* 8 letters + "1" + NUL, rounded */
#define LANE_LEDGER_MAX_LANES 256
#define LANE_LEDGER_MAX_HISTORY 1024
#define LANE_LEDGER_TOPIC_MAX 64
#define LANE_LEDGER_EVIDENCE_MAX 96

typedef enum {
    LANE_MISSING = 0,
    LANE_RUNNING,
    LANE_PARTIAL,
    LANE_STAGED,
    LANE_DONE,
    LANE_BLOCKED_OWNER,
    LANE_STATUS_COUNT
} LaneStatus;

typedef struct {
    char id[LANE_LEDGER_ID_BUF];
    char topic[LANE_LEDGER_TOPIC_MAX];
    char evidence[LANE_LEDGER_EVIDENCE_MAX];
    LaneStatus status;
} LaneEntry;

typedef struct {
    long seq; /* monotonic from 1, append-only */
    char id[LANE_LEDGER_ID_BUF];
    LaneStatus from_status;
    LaneStatus to_status;
    int owner_ruling_recorded;
} LaneHistoryEntry;

typedef struct {
    LaneEntry lanes[LANE_LEDGER_MAX_LANES];
    size_t lane_count;
    LaneHistoryEntry history[LANE_LEDGER_MAX_HISTORY];
    size_t history_count;
} LaneLedger;

/* ID algebra. All return 0 on success, -1 fail-closed (outputs
 * untouched on failure). */
int lane_id_valid(const char *id);
int lane_id_tier(const char *id, int *tier_out);
int lane_id_compare(const char *a, const char *b, int *cmp_out);
int lane_id_successor(const char *id, char *out, size_t out_size);
/* Number of lanes in a tier (26^tier), overflow-checked. */
int lane_tier_size(int tier, uint64_t *size_out);
/* Zero-based index of an ID within its tier. */
int lane_id_index(const char *id, uint64_t *index_out);

void lane_ledger_init(LaneLedger *ledger);

/* Register a lane. Unique ID, non-empty topic, initial status may
 * not be DONE (done is reached, never declared at birth) and
 * STAGED requires evidence. */
int lane_ledger_register(LaneLedger *ledger, const char *id,
                         const char *topic, LaneStatus initial,
                         const char *evidence);

/* Transition per the graph above. evidence may be NULL only when
 * the target is neither STAGED nor DONE; when supplied non-empty it
 * replaces the stored evidence. owner_ruling_recorded must be 1 to
 * leave BLOCKED_OWNER and is recorded in history either way. */
int lane_ledger_transition(LaneLedger *ledger, const char *id,
                           LaneStatus to, const char *evidence,
                           int owner_ruling_recorded);

int lane_ledger_find(const LaneLedger *ledger, const char *id,
                     LaneEntry *out);
size_t lane_ledger_count_status(const LaneLedger *ledger,
                                LaneStatus status);
/* Smallest registered lane (lane order) that is neither DONE nor
 * BLOCKED_OWNER: the next lane that can actually be worked. */
int lane_ledger_next_open(const LaneLedger *ledger, LaneEntry *out);
/* 1 only if every lane of the tier is registered and DONE. For
 * tier >= 3 the tier (17576+) exceeds ledger capacity, so this is
 * honestly 0 rather than a claim about unenumerated lanes. */
int lane_ledger_tier_complete(const LaneLedger *ledger, int tier);
/* Insertion-order-independent digest over id/topic/status/evidence. */
uint64_t lane_ledger_digest(const LaneLedger *ledger);
const char *lane_status_name(LaneStatus status);

#endif
