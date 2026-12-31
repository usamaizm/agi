#ifndef FORMAL_INVARIANTS_H
#define FORMAL_INVARIANTS_H

/*
 * formal_invariants — machine-checked state invariants for the two
 * gate-bearing stores: knowledge_base (epistemic status) and
 * rsi_loop (self-improvement stages).
 *
 * This is a checker, not a prover: it encodes the transition tables
 * and state invariants those modules claim, as pure predicates over
 * a snapshot, so tests (and any future caller) can verify a store
 * after arbitrary operation sequences and detect corruption or a
 * gate bypass. It mutates nothing, allocates nothing, and fails
 * closed: NULL or out-of-range input is a violation, never a pass.
 *
 * Honest limits: checking a snapshot proves that snapshot satisfies
 * the encoded invariants; it is not a formal proof over all
 * executions, and it covers knowledge_base facts — not the
 * knowledge_graph assertion store, whose Assertion has no basis
 * field to check. Knowledge promotion policy (who may promote, on
 * what evidence) is not decided here; only that ACCEPTED without a
 * recorded basis, and RSI promotion without a passing held-out
 * evaluation against the pre-registered bar, are violations.
 */

#include "knowledge_base.h"
#include "rsi_loop.h"

typedef enum {
    FORMAL_OK = 0,
    FORMAL_ERR_NULL,          /* NULL store */
    FORMAL_ERR_COUNT,         /* count above capacity / next_id regressed */
    FORMAL_ERR_ID,            /* duplicate, non-monotonic, or reused id */
    FORMAL_ERR_TEXT,          /* empty or unterminated fixed text field */
    FORMAL_ERR_STATUS,        /* status/stage/level outside its enum */
    FORMAL_ERR_BASIS,         /* ACCEPTED without basis, PROPOSED with one */
    FORMAL_ERR_CONFIDENCE,    /* non-finite or outside [0,1] */
    FORMAL_ERR_INTERVAL,      /* valid_until before valid_from */
    FORMAL_ERR_DUPLICATE,     /* duplicate live fact / node / capability */
    FORMAL_ERR_EVIDENCE,      /* VERIFIED capability without evidence */
    FORMAL_ERR_EDGE,          /* edge endpoint missing, self-edge, dup */
    FORMAL_ERR_BAR,           /* RSI bar invalid */
    FORMAL_ERR_PARENT,        /* RSI parent missing / depth inconsistent */
    FORMAL_ERR_GATE,          /* stage reached without its gate evidence */
    FORMAL_ERR_LEDGER         /* ledger seq/chain/transition illegal */
} FormalViolation;

/* Legal knowledge-fact transition. Promotion PROPOSED -> ACCEPTED
 * requires a valid non-NONE basis; retraction is reachable from
 * PROPOSED or ACCEPTED; RETRACTED is terminal; no demotion to
 * PROPOSED; identity transitions are not transitions. */
int formal_kb_transition_legal(KbFactStatus from, KbFactStatus to,
                               KbBasis basis);

/* Legal RSI stage transition as recorded in the ledger, including
 * the creation entry PROPOSED -> PROPOSED. Terminal stages
 * (REJECTED, ROLLED_BACK) have no outgoing transition; PROMOTED is
 * reachable only from EVALUATED_PASS and leaves only to
 * ROLLED_BACK. */
int formal_rsi_transition_legal(RsiStage from, RsiStage to);

/* Whole-store invariant checks. Return FORMAL_OK only if every
 * invariant holds; otherwise the first violation class found. */
FormalViolation formal_kb_check(const KnowledgeBase* kb);
FormalViolation formal_rsi_check(const RsiLoop* loop);

const char* formal_violation_name(FormalViolation v);

#endif
