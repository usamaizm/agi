#include "../population_archive.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);       \
            failures++;                                                 \
        }                                                               \
    } while (0)

static int close_to(double a, double b) { return fabs(a - b) < 1e-9; }

/* Cascade fixture: scripted stage scores, counts invocations so the
 * test can prove expensive stages never ran after a cheap failure. */
typedef struct {
    double scores[POPARCH_MAX_STAGES];
    size_t calls;
} Fixture;

static double fixture_eval(void *ctx, size_t stage) {
    Fixture *f = (Fixture *)ctx;
    f->calls++;
    return f->scores[stage];
}

int main(void) {
    PoparchArchive ar;
    PoparchOutcome out;
    double d1[2] = {0.05, 0.05};
    double d1b[2] = {0.06, 0.04}; /* same cell as d1 */
    double d2[2] = {0.95, 0.95};  /* far niche */
    double bad[2] = {1.5, 0.5};

    CHECK(poparch_init(&ar, 0) == POPARCH_ERR_INVALID);
    CHECK(poparch_init(&ar, POPARCH_MAX_ISLANDS + 1) == POPARCH_ERR_INVALID);
    CHECK(poparch_init(&ar, 2) == POPARCH_OK);

    /* MAP-Elites: diversity retained under selection pressure. A
     * weak candidate in an empty niche is kept; a weaker duplicate
     * of a filled niche is rejected; only a real improvement
     * replaces the incumbent. */
    CHECK(poparch_offer(&ar, 0, "champion", d1, 0.90, 1, 0.0, &out) ==
          POPARCH_OK);
    CHECK(out == POPARCH_INSERTED);
    CHECK(poparch_offer(&ar, 0, "weak-but-different", d2, 0.10, 1, 0.0,
                        &out) == POPARCH_OK);
    CHECK(out == POPARCH_INSERTED); /* niche diversity survives */
    CHECK(poparch_offer(&ar, 0, "worse-duplicate", d1b, 0.50, 2, 0.0,
                        &out) == POPARCH_OK);
    CHECK(out == POPARCH_REJECTED);
    CHECK(poparch_offer(&ar, 0, "barely-better", d1b, 0.905, 2, 0.01,
                        &out) == POPARCH_OK);
    CHECK(out == POPARCH_REJECTED); /* epsilon margin not cleared */
    CHECK(poparch_offer(&ar, 0, "better", d1b, 0.95, 2, 0.01, &out) ==
          POPARCH_OK);
    CHECK(out == POPARCH_REPLACED);
    CHECK(ar.entries == 2 && ar.inserted == 2 && ar.replaced == 1 &&
          ar.rejected == 2);
    CHECK(close_to(poparch_qd_score(&ar), 0.95 + 0.10));
    CHECK(close_to(poparch_coverage(&ar, 0),
                   2.0 / (double)POPARCH_CELLS_PER_ISLAND));

    /* Island isolation: the same niche on another island does not
     * compete with island 0's champion. */
    CHECK(poparch_offer(&ar, 1, "island1-weak", d1, 0.20, 1, 0.0, &out) ==
          POPARCH_OK);
    CHECK(out == POPARCH_INSERTED);
    CHECK(ar.entries == 3);

    /* Migration is explicit and counted; the elite must still win
     * its cell on the destination island, and the source retains it. */
    CHECK(poparch_migrate(&ar, 0, 1, 0.0, &out) == POPARCH_OK);
    CHECK(out == POPARCH_REPLACED); /* 0.95 beats island1's 0.20 */
    CHECK(ar.migrations == 1 && ar.entries == 3);
    CHECK(poparch_migrate(&ar, 0, 0, 0.0, &out) == POPARCH_ERR_INVALID);
    CHECK(ar.migrations == 1); /* invalid attempt not counted */

    /* Fail-closed offers change no state. */
    CHECK(poparch_offer(&ar, 0, "bad-desc", bad, 1.0, 1, 0.0, &out) ==
          POPARCH_ERR_INVALID);
    CHECK(poparch_offer(&ar, 0, "nan-score", d2, NAN, 1, 0.0, &out) ==
          POPARCH_ERR_INVALID);
    CHECK(poparch_offer(&ar, 7, "bad-island", d2, 1.0, 1, 0.0, &out) ==
          POPARCH_ERR_INVALID);
    CHECK(poparch_offer(&ar, 0, "", d2, 1.0, 1, 0.0, &out) ==
          POPARCH_ERR_INVALID);
    CHECK(ar.entries == 3);

    /* Deterministic tournament selection within an island. */
    {
        PoparchEntry parent;
        unsigned int rng = 12345u, rng2 = 12345u;
        PoparchEntry parent2;
        CHECK(poparch_select_parent(&ar, 0, 8, &rng, &parent) ==
              POPARCH_OK);
        CHECK(poparch_select_parent(&ar, 0, 8, &rng2, &parent2) ==
              POPARCH_OK);
        CHECK(strcmp(parent.id, parent2.id) == 0); /* reproducible */
        CHECK(rng == rng2 && rng != 12345u);
        rng = 0;
        CHECK(poparch_select_parent(&ar, 0, 8, &rng, &parent) ==
              POPARCH_ERR_INVALID);
    }

    /* Evaluator cascade: cheap failure short-circuits expensive
     * stages; order is validated before anything runs. */
    {
        PoparchStage stages[3] = {{1.0, 0.5}, {10.0, 0.6}, {100.0, 0.7}};
        PoparchStage unordered[2] = {{10.0, 0.5}, {1.0, 0.5}};
        PoparchCascadeResult r;
        Fixture f;
        memset(&f, 0, sizeof(f));
        f.scores[0] = 0.4; /* fails cheap stage */
        f.scores[1] = 0.9;
        f.scores[2] = 0.9;
        CHECK(poparch_cascade_run(stages, 3, fixture_eval, &f, &r) ==
              POPARCH_OK);
        CHECK(r.passed == 0 && r.failed_stage == 0 && r.stages_run == 1);
        CHECK(f.calls == 1); /* expensive evaluators never ran */
        CHECK(close_to(r.cost_spent, 1.0) && close_to(r.cost_saved, 110.0));

        f.calls = 0;
        f.scores[0] = 0.9;
        f.scores[1] = 0.9;
        f.scores[2] = 0.9;
        CHECK(poparch_cascade_run(stages, 3, fixture_eval, &f, &r) ==
              POPARCH_OK);
        CHECK(r.passed == 1 && r.stages_run == 3 && f.calls == 3);
        CHECK(close_to(r.cost_spent, 111.0) && close_to(r.cost_saved, 0.0));

        f.calls = 0;
        CHECK(poparch_cascade_run(unordered, 2, fixture_eval, &f, &r) ==
              POPARCH_ERR_ORDER);
        CHECK(f.calls == 0); /* nothing evaluated on bad order */

        f.scores[0] = NAN; /* non-finite evaluator output fails closed */
        CHECK(poparch_cascade_run(stages, 3, fixture_eval, &f, &r) ==
              POPARCH_OK);
        CHECK(r.passed == 0 && r.stages_run == 1);
    }

    /* Emergence feed: real retained population exported with
     * measured scores, interaction edges by descriptor radius,
     * giant-component fraction, and constant candidate-only gates. */
    {
        PoparchArchive pop;
        PoparchNode nodes[16];
        PoparchEdge edges[64];
        PoparchEmergenceFeed feed;
        double a[2] = {0.10, 0.10}, b[2] = {0.30, 0.10}, c[2] = {0.50, 0.10};
        double far[2] = {0.95, 0.95};
        CHECK(poparch_init(&pop, 1) == POPARCH_OK);
        CHECK(poparch_offer(&pop, 0, "a", a, 0.3, 1, 0.0, NULL) ==
              POPARCH_OK);
        CHECK(poparch_offer(&pop, 0, "b", b, 0.5, 1, 0.0, NULL) ==
              POPARCH_OK);
        CHECK(poparch_offer(&pop, 0, "c", c, 0.7, 1, 0.0, NULL) ==
              POPARCH_OK);
        CHECK(poparch_offer(&pop, 0, "far", far, 0.9, 1, 0.0, NULL) ==
              POPARCH_OK);
        /* radius 0.25 chains a-b-c; far stays isolated: giant 3/4. */
        CHECK(poparch_export_emergence(&pop, 0.25, nodes, 16, edges, 64,
                                       &feed) == POPARCH_OK);
        CHECK(feed.nodes == 4 && feed.edges == 2);
        CHECK(close_to(feed.giant_fraction, 0.75));
        CHECK(feed.requires_sandbox == 1 && feed.requires_heldout == 1);
        CHECK(feed.promotes == 0 && feed.knowledge_accepted == 0);
        /* Too-small buffers fail with no partial export claim. */
        CHECK(poparch_export_emergence(&pop, 0.25, nodes, 2, edges, 64,
                                       &feed) == POPARCH_ERR_INVALID);
        CHECK(poparch_export_emergence(&pop, 0.25, nodes, 16, edges, 1,
                                       &feed) == POPARCH_ERR_INVALID);
        CHECK(poparch_export_emergence(&pop, -1.0, nodes, 16, edges, 64,
                                       &feed) == POPARCH_ERR_INVALID);
    }

    if (failures) {
        printf("test_population_archive: %d failures\n", failures);
        return 1;
    }
    printf("test_population_archive: OK\n");
    return 0;
}
