#include "ttc.h"

#include <string.h>

static int valid_batch(const TtcQuery *q, int n, int budget) {
    if (!q || n < 1 || n > TTC_MAX_QUERIES) return 0;
    if (budget < 0 || budget > TTC_MAX_BUDGET) return 0;
    for (int i = 0; i < n; i++) {
        if (!q[i].subject[0] || !q[i].predicate[0] || !q[i].object[0])
            return 0;
        if (!memchr(q[i].subject, '\0', sizeof(q[i].subject)) ||
            !memchr(q[i].predicate, '\0', sizeof(q[i].predicate)) ||
            !memchr(q[i].object, '\0', sizeof(q[i].object)))
            return 0;
        if (q[i].priority < 1 || q[i].priority > 100) return 0;
        if (q[i].min_hops < 1 ||
            q[i].min_hops > REASONING_CHAIN_MAX_HOPS)
            return 0;
        if (q[i].want_hops < q[i].min_hops ||
            q[i].want_hops > REASONING_CHAIN_MAX_HOPS)
            return 0;
    }
    return 1;
}

/* Priority order: higher priority first, ties by input index. */
static void priority_order(const TtcQuery *q, int n, int *order) {
    for (int i = 0; i < n; i++) order[i] = i;
    for (int i = 1; i < n; i++) {
        int key = order[i], j = i - 1;
        while (j >= 0 &&
               (q[order[j]].priority < q[key].priority ||
                (q[order[j]].priority == q[key].priority &&
                 order[j] > key))) {
            order[j + 1] = order[j];
            j--;
        }
        order[j + 1] = key;
    }
}

int ttc_allocate(const TtcQuery *queries, int n, int budget,
                 int *alloc_out) {
    if (!alloc_out || !valid_batch(queries, n, budget)) return -1;
    int order[TTC_MAX_QUERIES];
    int alloc[TTC_MAX_QUERIES] = {0};
    priority_order(queries, n, order);
    int remaining = budget;
    /* Phase 1: min_hops in priority order, all-or-nothing per query
     * (a partial minimum cannot complete the shortest useful chain
     * the caller declared, so it is not dealt). */
    for (int k = 0; k < n && remaining > 0; k++) {
        int i = order[k];
        if (remaining >= queries[i].min_hops) {
            alloc[i] = queries[i].min_hops;
            remaining -= queries[i].min_hops;
        }
    }
    /* Phase 2: round-robin extra hops in priority order, only to
     * queries that received their minimum, up to want_hops. */
    int progressed = 1;
    while (remaining > 0 && progressed) {
        progressed = 0;
        for (int k = 0; k < n && remaining > 0; k++) {
            int i = order[k];
            if (alloc[i] > 0 && alloc[i] < queries[i].want_hops) {
                alloc[i]++;
                remaining--;
                progressed = 1;
            }
        }
    }
    memcpy(alloc_out, alloc, sizeof(int) * (size_t)n);
    return 0;
}

int ttc_run(ReasoningState *r, const TtcQuery *queries, int n,
            int budget, TtcResult *results, TtcReport *report) {
    if (!r || !valid_batch(queries, n, budget)) return -1;
    int alloc[TTC_MAX_QUERIES];
    if (ttc_allocate(queries, n, budget, alloc) != 0) return -1;

    TtcReport rep;
    memset(&rep, 0, sizeof(rep));
    rep.queries = n;
    rep.budget = budget;
    double strength_sum = 0.0;

    for (int i = 0; i < n; i++) {
        TtcResult res;
        memset(&res, 0, sizeof(res));
        res.allocated_hops = alloc[i];
        if (alloc[i] == 0) {
            res.abstained = 1; /* no budget: counted abstention */
        } else {
            ReasoningChainAnswer ans;
            if (reasoning_consult_chain(r, queries[i].subject,
                                        queries[i].predicate,
                                        queries[i].object, alloc[i],
                                        &ans) != 0) {
                res.abstained = 1;
                res.spent = alloc[i];
            } else if (ans.found) {
                res.found = 1;
                res.verified = ans.verified;
                res.strength = ans.strength;
                res.spent = ans.hop_count;
            } else {
                res.abstained = 1;
                res.spent = alloc[i];
            }
        }
        if (res.found) {
            rep.answered++;
            strength_sum += (double)res.strength;
            if (res.verified) rep.verified++;
        } else {
            rep.abstained++;
        }
        rep.spent += res.spent;
        if (results) results[i] = res;
    }
    rep.unspent = budget - rep.spent;
    if (rep.unspent < 0) rep.unspent = 0; /* spent <= allocated sum */
    rep.mean_strength_answered =
        rep.answered ? (float)(strength_sum / rep.answered) : 0.0f;
    if (report) *report = rep;
    return 0;
}

int ttc_measure_tradeoff(const TtcQuery *queries, int n,
                         const int *budgets, int rows,
                         TtcReport *out_rows) {
    if (!budgets || !out_rows || rows < 1 ||
        rows > TTC_MAX_TRADEOFF_ROWS)
        return -1;
    if (!valid_batch(queries, n, 0)) return -1;
    for (int i = 0; i < rows; i++)
        if (budgets[i] < 0 || budgets[i] > TTC_MAX_BUDGET) return -1;
    for (int i = 0; i < rows; i++) {
        ReasoningState fresh;
        reasoning_init(&fresh);
        if (ttc_run(&fresh, queries, n, budgets[i], NULL,
                    &out_rows[i]) != 0)
            return -1;
    }
    return 0;
}
