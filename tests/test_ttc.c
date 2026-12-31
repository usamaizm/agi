/* tests/test_ttc.c — bounded test-time compute allocation.
 *
 * SYNTHETIC fixture: hand-built is_a chains of length 1, 2 and 4
 * plus one unanswerable query. The tradeoff rows measured here
 * describe this fixture only; they are not capability or
 * generalization evidence.
 */
#include "knowledge_graph.h"
#include "tests/kg_seed_accepted.h"
#include "ttc.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

void module_create(Module *module, const char *name, void *state,
                   ModuleInit init, ModuleRun run, ModuleCleanup cleanup) {
    (void)module; (void)name; (void)state;
    (void)init; (void)run; (void)cleanup;
}

static void add_accepted(const char *s, const char *o) {
    Assertion a;
    memset(&a, 0, sizeof(a));
    strcpy(a.subject, s);
    strcpy(a.predicate, "is_a");
    strcpy(a.object, o);
    a.category = ASSERT_INTERPRETIVE;
    a.source_type = SRC_TEXT_PARSE;
    strcpy(a.source_id, "ttc-synthetic-fixture");
    strcpy(a.method, "fixture");
    a.episode_id = -1;
    a.confidence = 0.95f;
    a.status = ASSERT_ACCEPTED; /* synthetic fixture only */
    a.supersedes_id = -1;
    a.retracts_id = -1;
    assert(kg_seed_accepted(&a) > 0); /* truth hardening: ACCEPTED only via v2 restore */
}

static TtcQuery q(const char *s, const char *o, int prio, int mn,
                  int want) {
    TtcQuery t;
    memset(&t, 0, sizeof(t));
    strcpy(t.subject, s);
    strcpy(t.predicate, "is_a");
    strcpy(t.object, o);
    t.priority = prio;
    t.min_hops = mn;
    t.want_hops = want;
    return t;
}

int main(void) {
    assert(kg_init() == 0);
    /* Synthetic chains: a->b (1), c->d->e (2), f->g->h->i->j (4). */
    add_accepted("a", "b");
    add_accepted("c", "d"); add_accepted("d", "e");
    add_accepted("f", "g"); add_accepted("g", "h");
    add_accepted("h", "i"); add_accepted("i", "j");

    TtcQuery batch[4] = {
        q("f", "j", 90, 1, 8),   /* needs 4 hops, top priority */
        q("a", "b", 50, 1, 2),   /* needs 1 */
        q("c", "e", 50, 1, 4),   /* needs 2 */
        q("x", "y", 10, 1, 4),   /* unanswerable: must abstain */
    };

    /* Allocation: deterministic, bounded, priority-first. */
    int alloc[4] = {-1, -1, -1, -1};
    assert(ttc_allocate(batch, 4, 0, alloc) == 0);
    assert(alloc[0] == 0 && alloc[1] == 0 && alloc[2] == 0 &&
           alloc[3] == 0);
    assert(ttc_allocate(batch, 4, 2, alloc) == 0);
    assert(alloc[0] == 1 && alloc[1] == 1 && alloc[2] == 0 &&
           alloc[3] == 0); /* mins by priority, then budget out */
    assert(ttc_allocate(batch, 4, TTC_MAX_BUDGET, alloc) == 0);
    assert(alloc[0] == 8 && alloc[1] == 2 && alloc[2] == 4 &&
           alloc[3] == 4);

    /* Invalid input fails closed, outputs untouched. */
    TtcQuery bad = batch[0];
    bad.priority = 0;
    int sentinel[4] = {7, 7, 7, 7};
    assert(ttc_allocate(&bad, 1, 4, sentinel) == -1);
    assert(sentinel[0] == 7);
    assert(ttc_allocate(batch, 4, TTC_MAX_BUDGET + 1, alloc) == -1);
    assert(ttc_allocate(batch, 0, 4, alloc) == -1);
    assert(ttc_run(NULL, batch, 4, 4, NULL, NULL) == -1);

    /* Zero budget: everything abstains, counted. */
    ReasoningState r;
    reasoning_init(&r);
    TtcResult res[4];
    TtcReport rep;
    assert(ttc_run(&r, batch, 4, 0, res, &rep) == 0);
    assert(rep.answered == 0 && rep.abstained == 4);
    assert(rep.spent == 0 && rep.unspent == 0);

    /* Measured tradeoff on the SYNTHETIC fixture: more budget
     * answers monotonically more, abstentions always counted,
     * spent never exceeds budget. */
    int budgets[5] = {0, 3, 6, 10, 18};
    TtcReport rows[5];
    assert(ttc_measure_tradeoff(batch, 4, budgets, 5, rows) == 0);
    for (int i = 0; i < 5; i++) {
        assert(rows[i].answered + rows[i].abstained == 4);
        assert(rows[i].spent <= rows[i].budget);
        assert(rows[i].unspent == rows[i].budget - rows[i].spent);
        if (i > 0) assert(rows[i].answered >= rows[i - 1].answered);
        printf("synthetic tradeoff budget=%d answered=%d "
               "abstained=%d spent=%d mean_strength=%.3f\n",
               rows[i].budget, rows[i].answered, rows[i].abstained,
               rows[i].spent, (double)rows[i].mean_strength_answered);
    }
    assert(rows[0].answered == 0);
    assert(rows[4].answered == 3); /* x->y abstains at any budget */
    assert(rows[4].abstained == 1);

    /* Full budget run: per-query results, spent = hops used or
     * full allocation on abstaining search. */
    reasoning_init(&r);
    assert(ttc_run(&r, batch, 4, 18, res, &rep) == 0);
    assert(res[0].found && res[0].spent == 4);
    assert(res[1].found && res[1].spent == 1);
    assert(res[2].found && res[2].spent == 2);
    assert(res[3].abstained && res[3].spent == 4);
    assert(rep.answered == 3 && rep.abstained == 1);
    assert(rep.spent == 11 && rep.unspent == 7);

    printf("test_ttc: OK (synthetic fixture)\n");
    return 0;
}
