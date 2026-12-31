#include "emergence_rsi.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

/* Structured population: a 12-node micro-proposal cluster whose
 * interactions form at density 400, plus 8 peripheral nodes whose
 * interactions form late. 29 edges total. */
static void build_structured(EmergenceRsi* p, int reversed) {
    int i;
    assert(emergence_rsi_init(p) == EMERGENCE_RSI_OK);
    if (!reversed) {
        for (i = 1; i <= 20; i++) {
            assert(emergence_rsi_add_node(p, i, 100) == EMERGENCE_RSI_OK);
        }
        for (i = 1; i < 12; i++) {
            assert(emergence_rsi_add_edge(p, i, i + 1, 400) ==
                   EMERGENCE_RSI_OK);
        }
        for (i = 1; i + 2 <= 12; i++) {
            assert(emergence_rsi_add_edge(p, i, i + 2, 900) ==
                   EMERGENCE_RSI_OK);
        }
        for (i = 13; i < 20; i++) {
            assert(emergence_rsi_add_edge(p, i, i + 1, 900) ==
                   EMERGENCE_RSI_OK);
        }
        assert(emergence_rsi_add_edge(p, 12, 13, 950) == EMERGENCE_RSI_OK);
    } else {
        /* Same population, opposite insertion order everywhere. */
        for (i = 20; i >= 1; i--) {
            assert(emergence_rsi_add_node(p, i, 100) == EMERGENCE_RSI_OK);
        }
        assert(emergence_rsi_add_edge(p, 13, 12, 950) == EMERGENCE_RSI_OK);
        for (i = 19; i >= 13; i--) {
            assert(emergence_rsi_add_edge(p, i + 1, i, 900) ==
                   EMERGENCE_RSI_OK);
        }
        for (i = 10; i >= 1; i--) {
            assert(emergence_rsi_add_edge(p, i + 2, i, 900) ==
                   EMERGENCE_RSI_OK);
        }
        for (i = 11; i >= 1; i--) {
            assert(emergence_rsi_add_edge(p, i + 1, i, 400) ==
                   EMERGENCE_RSI_OK);
        }
    }
}

static EmergenceRsiConfig config(void) {
    EmergenceRsiConfig c = {11, 42u, 100, 50, 500};
    return c;
}

int main(void) {
    EmergenceRsi p;
    EmergenceRsiSweep sweep;
    EmergenceRsiConfig cfg = config();
    EmergenceRsiStats stats;
    size_t i;

    /* Invalid inputs fail closed, state untouched. */
    assert(emergence_rsi_init(NULL) == EMERGENCE_RSI_ERR_INVALID);
    assert(emergence_rsi_init(&p) == EMERGENCE_RSI_OK);
    assert(emergence_rsi_add_node(&p, 0, 100) == EMERGENCE_RSI_ERR_INVALID);
    assert(emergence_rsi_add_node(&p, -3, 100) == EMERGENCE_RSI_ERR_INVALID);
    assert(emergence_rsi_add_node(&p, 1, -1) == EMERGENCE_RSI_ERR_INVALID);
    assert(emergence_rsi_add_node(&p, 1, 1001) == EMERGENCE_RSI_ERR_INVALID);
    assert(emergence_rsi_add_node(&p, 1, 100) == EMERGENCE_RSI_OK);
    assert(emergence_rsi_add_node(&p, 1, 50) == EMERGENCE_RSI_ERR_DUPLICATE);
    assert(emergence_rsi_add_node(&p, 2, 100) == EMERGENCE_RSI_OK);
    assert(emergence_rsi_add_edge(&p, 1, 1, 100) ==
           EMERGENCE_RSI_ERR_INVALID);
    assert(emergence_rsi_add_edge(&p, 1, 99, 100) ==
           EMERGENCE_RSI_ERR_NOT_FOUND);
    assert(emergence_rsi_add_edge(&p, 1, 2, -1) ==
           EMERGENCE_RSI_ERR_INVALID);
    assert(emergence_rsi_add_edge(&p, 1, 2, 1001) ==
           EMERGENCE_RSI_ERR_INVALID);
    assert(emergence_rsi_add_edge(&p, 2, 1, 100) == EMERGENCE_RSI_OK);
    assert(emergence_rsi_add_edge(&p, 1, 2, 200) ==
           EMERGENCE_RSI_ERR_DUPLICATE);
    emergence_rsi_stats(&p, &stats);
    assert(stats.nodes == 2 && stats.edges == 1);
    assert(stats.rejected_inputs == 10);
    assert(stats.sweeps_run == 0 && stats.candidates_emitted == 0);

    /* Invalid sweeps fail closed and leave *out untouched. */
    memset(&sweep, 0x5a, sizeof(sweep));
    {
        EmergenceRsi empty;
        EmergenceRsi one;
        EmergenceRsi zero_gain;
        EmergenceRsiConfig bad = cfg;
        assert(emergence_rsi_init(&empty) == EMERGENCE_RSI_OK);
        assert(emergence_rsi_sweep(&empty, &cfg, &sweep) ==
               EMERGENCE_RSI_ERR_INVALID);
        assert(emergence_rsi_init(&one) == EMERGENCE_RSI_OK);
        assert(emergence_rsi_add_node(&one, 1, 100) == EMERGENCE_RSI_OK);
        assert(emergence_rsi_sweep(&one, &cfg, &sweep) ==
               EMERGENCE_RSI_ERR_INVALID);
        assert(emergence_rsi_init(&zero_gain) == EMERGENCE_RSI_OK);
        assert(emergence_rsi_add_node(&zero_gain, 1, 0) ==
               EMERGENCE_RSI_OK);
        assert(emergence_rsi_add_node(&zero_gain, 2, 0) ==
               EMERGENCE_RSI_OK);
        assert(emergence_rsi_sweep(&zero_gain, &cfg, &sweep) ==
               EMERGENCE_RSI_ERR_INVALID);
        bad.steps = 1;
        assert(emergence_rsi_sweep(&p, &bad, &sweep) ==
               EMERGENCE_RSI_ERR_INVALID);
        bad = cfg;
        bad.steps = EMERGENCE_RSI_MAX_STEPS + 1;
        assert(emergence_rsi_sweep(&p, &bad, &sweep) ==
               EMERGENCE_RSI_ERR_INVALID);
        bad = cfg;
        bad.min_crossover_delta_per_mille = 0;
        assert(emergence_rsi_sweep(&p, &bad, &sweep) ==
               EMERGENCE_RSI_ERR_INVALID);
        bad = cfg;
        bad.min_null_margin_per_mille = -1;
        assert(emergence_rsi_sweep(&p, &bad, &sweep) ==
               EMERGENCE_RSI_ERR_INVALID);
        bad = cfg;
        bad.giant_threshold_per_mille = 0;
        assert(emergence_rsi_sweep(&p, &bad, &sweep) ==
               EMERGENCE_RSI_ERR_INVALID);
        assert(emergence_rsi_sweep(&p, NULL, &sweep) ==
               EMERGENCE_RSI_ERR_INVALID);
        assert(emergence_rsi_sweep(&p, &cfg, NULL) ==
               EMERGENCE_RSI_ERR_INVALID);
        assert(((unsigned char*)&sweep)[0] == 0x5a);
    }

    /* Structured population: percolation crossover at density 400
     * clears every gate and emits a candidate-only seed. */
    build_structured(&p, 0);
    assert(emergence_rsi_sweep(&p, &cfg, &sweep) == EMERGENCE_RSI_OK);
    assert(sweep.step_count == 11);
    assert(sweep.node_count == 20 && sweep.edge_count == 29);
    assert(sweep.total_gain_per_mille == 2000);
    for (i = 0; i < sweep.step_count; i++) {
        const EmergenceRsiStep* s = &sweep.steps[i];
        /* Exact accounting at every step. */
        assert(s->active_edges + s->inactive_edges == 29);
        assert(s->giant_nodes + s->rest_nodes == 20);
        /* The null permutes thresholds, so its active count matches. */
        assert(s->null_active_edges == s->active_edges);
        assert(s->threshold_twin_score_per_mille == 0 ||
               s->threshold_twin_score_per_mille == 1000);
        if (i > 0) {
            assert(s->giant_fraction_per_mille >=
                   sweep.steps[i - 1].giant_fraction_per_mille);
            assert(s->continuous_score_per_mille >=
                   sweep.steps[i - 1].continuous_score_per_mille);
        }
    }
    assert(sweep.steps[0].density_per_mille == 0);
    assert(sweep.steps[0].giant_nodes == 1);
    assert(sweep.steps[0].continuous_score_per_mille == 50);
    assert(sweep.steps[10].density_per_mille == 1000);
    assert(sweep.steps[10].giant_nodes == 20);
    assert(sweep.steps[10].continuous_score_per_mille == 1000);
    assert(sweep.crossover_step == 4);
    assert(sweep.steps[4].density_per_mille == 400);
    assert(sweep.steps[4].giant_nodes == 12);
    assert(sweep.steps[4].giant_fraction_per_mille == 600);
    assert(sweep.steps[4].continuous_score_per_mille == 380);
    assert(sweep.steps[4].threshold_twin_score_per_mille == 1000);
    assert(sweep.steps[3].threshold_twin_score_per_mille == 0);
    assert(sweep.steps[4].null_continuous_score_per_mille == 180);
    assert(sweep.candidate_found);
    assert(sweep.seed.status == EMERGENCE_RSI_SEED_CANDIDATE_ONLY);
    assert(strcmp(emergence_rsi_seed_status_name(sweep.seed.status),
                  "candidate-only") == 0);
    assert(strcmp(sweep.seed.suggested_target,
                  "emergence-micro-proposal-bundle") == 0);
    assert(sweep.seed.crossover_density_per_mille == 400);
    assert(sweep.seed.continuous_delta_per_mille == 330);
    assert(sweep.seed.null_margin_per_mille == 200);
    assert(sweep.seed.member_count == 12);
    for (i = 0; i < sweep.seed.member_count; i++) {
        assert(sweep.seed.member_ids[i] == (int)i + 1);
    }
    /* The seed can only trigger the ordinary RSI loop: sandbox and
     * held-out gates always required, promotion and knowledge
     * acceptance never granted here. */
    assert(sweep.seed.requires_sandbox == 1);
    assert(sweep.seed.requires_heldout == 1);
    assert(sweep.seed.promotes == 0);
    assert(sweep.seed.knowledge_accepted == 0);
    emergence_rsi_stats(&p, &stats);
    assert(stats.sweeps_run == 1 && stats.candidates_emitted == 1);

    /* Determinism and insertion-order independence, null included. */
    {
        EmergenceRsi q;
        EmergenceRsiSweep again;
        build_structured(&q, 1);
        assert(emergence_rsi_sweep(&q, &cfg, &again) == EMERGENCE_RSI_OK);
        assert(again.candidate_found == sweep.candidate_found);
        assert(again.crossover_step == sweep.crossover_step);
        for (i = 0; i < sweep.step_count; i++) {
            assert(again.steps[i].giant_fraction_per_mille ==
                   sweep.steps[i].giant_fraction_per_mille);
            assert(again.steps[i].continuous_score_per_mille ==
                   sweep.steps[i].continuous_score_per_mille);
            assert(again.steps[i].null_giant_fraction_per_mille ==
                   sweep.steps[i].null_giant_fraction_per_mille);
            assert(again.steps[i].null_continuous_score_per_mille ==
                   sweep.steps[i].null_continuous_score_per_mille);
        }
        assert(again.seed.member_count == sweep.seed.member_count);
        for (i = 0; i < sweep.seed.member_count; i++) {
            assert(again.seed.member_ids[i] == sweep.seed.member_ids[i]);
        }
    }

    /* Pre-registered gates bite: a margin or delta floor above the
     * measured values means no candidate, however sharp the twin. */
    {
        EmergenceRsiConfig strict = cfg;
        EmergenceRsiSweep none;
        strict.min_null_margin_per_mille = 201;
        assert(emergence_rsi_sweep(&p, &strict, &none) ==
               EMERGENCE_RSI_OK);
        assert(!none.candidate_found);
        assert(none.seed.status == EMERGENCE_RSI_SEED_NONE);
        assert(none.seed.member_count == 0);
        assert(none.seed.requires_sandbox == 1);
        assert(none.seed.requires_heldout == 1);
        assert(none.seed.promotes == 0);
        assert(none.seed.knowledge_accepted == 0);
        strict = cfg;
        strict.min_crossover_delta_per_mille = 331;
        assert(emergence_rsi_sweep(&p, &strict, &none) ==
               EMERGENCE_RSI_OK);
        assert(!none.candidate_found);
    }

    /* Schaeffer control: gradual merging makes the threshold twin
     * jump 0 -> 1000 while the continuous score only creeps. That
     * is a metric artifact, not a candidate. */
    {
        EmergenceRsi gradual;
        EmergenceRsiSweep g;
        int twin_jumped = 0;
        assert(emergence_rsi_init(&gradual) == EMERGENCE_RSI_OK);
        for (i = 1; i <= 20; i++) {
            assert(emergence_rsi_add_node(&gradual, (int)i, 100) ==
                   EMERGENCE_RSI_OK);
        }
        /* Pairs form first, then merge one pair at a time. */
        for (i = 1; i < 20; i += 2) {
            assert(emergence_rsi_add_edge(&gradual, (int)i, (int)i + 1,
                                          100) == EMERGENCE_RSI_OK);
        }
        for (i = 2; i < 20; i += 2) {
            assert(emergence_rsi_add_edge(&gradual, (int)i, (int)i + 1,
                                          100 + (int)i * 40) ==
                   EMERGENCE_RSI_OK);
        }
        {
            /* Fine sweep: merges land one at a time, so the
             * continuous rise at the crossover stays small. */
            EmergenceRsiConfig fine = cfg;
            fine.steps = EMERGENCE_RSI_MAX_STEPS;
            assert(emergence_rsi_sweep(&gradual, &fine, &g) ==
                   EMERGENCE_RSI_OK);
        }
        for (i = 1; i < g.step_count; i++) {
            if (g.steps[i - 1].threshold_twin_score_per_mille == 0 &&
                g.steps[i].threshold_twin_score_per_mille == 1000) {
                twin_jumped = 1;
            }
        }
        assert(twin_jumped);
        assert(g.crossover_step > 0);
        assert(!g.candidate_found);
        assert(g.seed.status == EMERGENCE_RSI_SEED_NONE);
    }

    /* No interactions: no crossover, constant continuous score. */
    {
        EmergenceRsi isolated;
        EmergenceRsiSweep iso;
        assert(emergence_rsi_init(&isolated) == EMERGENCE_RSI_OK);
        for (i = 1; i <= 10; i++) {
            assert(emergence_rsi_add_node(&isolated, (int)i, 100) ==
                   EMERGENCE_RSI_OK);
        }
        assert(emergence_rsi_sweep(&isolated, &cfg, &iso) ==
               EMERGENCE_RSI_OK);
        assert(iso.crossover_step == -1);
        assert(!iso.candidate_found);
        for (i = 0; i < iso.step_count; i++) {
            assert(iso.steps[i].giant_nodes == 1);
            assert(iso.steps[i].continuous_score_per_mille == 100);
            assert(iso.steps[i].active_edges == 0);
        }
    }

    /* Structure already present at zero density is not a
     * density-driven crossover. */
    {
        EmergenceRsi preformed;
        EmergenceRsiSweep pre;
        assert(emergence_rsi_init(&preformed) == EMERGENCE_RSI_OK);
        for (i = 1; i <= 20; i++) {
            assert(emergence_rsi_add_node(&preformed, (int)i, 100) ==
                   EMERGENCE_RSI_OK);
        }
        for (i = 1; i < 12; i++) {
            assert(emergence_rsi_add_edge(&preformed, (int)i, (int)i + 1,
                                          0) == EMERGENCE_RSI_OK);
        }
        assert(emergence_rsi_sweep(&preformed, &cfg, &pre) ==
               EMERGENCE_RSI_OK);
        assert(pre.crossover_step == 0);
        assert(!pre.candidate_found);
    }

    /* Capacity bound fails closed. */
    {
        EmergenceRsi full;
        assert(emergence_rsi_init(&full) == EMERGENCE_RSI_OK);
        for (i = 1; i <= EMERGENCE_RSI_MAX_NODES; i++) {
            assert(emergence_rsi_add_node(&full, (int)i, 1) ==
                   EMERGENCE_RSI_OK);
        }
        assert(emergence_rsi_add_node(&full, 9999, 1) ==
               EMERGENCE_RSI_ERR_FULL);
    }

    printf("test_emergence_rsi: OK\n");
    return 0;
}
