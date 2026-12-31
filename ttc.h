#ifndef TTC_H
#define TTC_H

#include "reasoning.h"

/* Test-time compute (TTC): bounded deliberation budget allocation
 * for reasoning chains.
 *
 * A caller presents a batch of chain queries, each with a priority
 * and a hop window [min_hops, want_hops], plus one total budget in
 * hop units. The allocator distributes the budget deterministically
 * (highest priority first, ties by input order): every query first
 * receives its min_hops if the budget allows, then remaining units
 * are dealt round-robin in priority order up to want_hops.
 *
 * ttc_run then executes each query through reasoning_consult_chain
 * (ACCEPTED assertions only; nothing is promoted or written to the
 * store) with its allocated max_hops. A query allocated zero hops,
 * or whose chain is not found within its allocation, ABSTAINS and
 * is counted as an abstention in the report -- abstentions are
 * never silently dropped from the denominator.
 *
 * Spent accounting: a found chain spends its hop_count; an
 * abstaining search spends its full allocation (the search really
 * was performed); a zero-allocation query spends zero.
 *
 * Bounds are hard: at most TTC_MAX_QUERIES queries and
 * TTC_MAX_BUDGET hop units per run. Invalid input fails closed
 * (-1) with outputs untouched.
 *
 * The tradeoff measurement (ttc_measure_tradeoff) re-runs the same
 * batch at several budgets and reports answered/abstained/spent
 * per budget. It is a measurement instrument, not a capability
 * claim: results depend entirely on the caller's fixture, and the
 * in-repo test fixture is SYNTHETIC and labelled as such.
 */

#define TTC_MAX_QUERIES 32
#define TTC_MAX_BUDGET 256
#define TTC_MAX_TRADEOFF_ROWS 16

typedef struct {
    char subject[64];
    char predicate[32];
    char object[64];
    int priority;  /* 1..100, higher deliberates first */
    int min_hops;  /* 1..REASONING_CHAIN_MAX_HOPS */
    int want_hops; /* min_hops..REASONING_CHAIN_MAX_HOPS */
} TtcQuery;

typedef struct {
    int allocated_hops;
    int found;
    int verified;
    int abstained; /* counted, never dropped */
    int spent;
    float strength;
} TtcResult;

typedef struct {
    int queries;
    int answered;  /* found */
    int verified;
    int abstained; /* queries - answered, always */
    int budget;
    int spent;
    int unspent;   /* budget - spent, >= 0 */
    float mean_strength_answered; /* 0 when answered == 0 */
} TtcReport;

/* Deterministic allocation only; no reasoning performed.
 * alloc_out[i] in 0..want_hops, sum <= budget.
 * Returns 0 on success, -1 on invalid input (outputs untouched). */
int ttc_allocate(const TtcQuery *queries, int n, int budget,
                 int *alloc_out);

/* Allocate and execute. results/report may be NULL individually.
 * Returns 0 when the batch ran (abstentions included), -1 on
 * invalid input with reasoning state untouched. */
int ttc_run(ReasoningState *r, const TtcQuery *queries, int n,
            int budget, TtcResult *results, TtcReport *report);

/* Measured tradeoff: run the batch at each budget in budgets[]
 * (each 0..TTC_MAX_BUDGET), one fresh reasoning state per row so
 * rows do not contaminate each other. Rows are reports in input
 * order. Synthetic-fixture results must be labelled synthetic by
 * the caller; this function makes no generalization claim. */
int ttc_measure_tradeoff(const TtcQuery *queries, int n,
                         const int *budgets, int rows,
                         TtcReport *out_rows);

#endif
