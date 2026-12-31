#include <assert.h>
#include <stdio.h>
#include <string.h>

#include "../assembly.h"
#include "../emergence_yield.h"
#include "../router.h"

/* Real records only, built through the assembly/router APIs. */
static void build_records(Assembly* assembly, RouterState* router) {
    assert(assembly_init(assembly) == ASSEMBLY_OK);
    const char* names[] = {"router", "scheduler", "reactor", "kernel",
                           "cognition", "knowledge_graph", "learning",
                           "memory"};
    for (size_t i = 0; i < sizeof(names) / sizeof(names[0]); i++)
        assert(assembly_add_node(assembly, names[i], i < 2) ==
               ASSEMBLY_OK);
    const char* routes[][2] = {{"router", "scheduler"},
                               {"router", "reactor"},
                               {"scheduler", "kernel"},
                               {"kernel", "cognition"},
                               {"cognition", "knowledge_graph"},
                               {"knowledge_graph", "learning"},
                               {"learning", "memory"}};
    uint64_t tick = 0;
    for (size_t i = 0; i < sizeof(routes) / sizeof(routes[0]); i++)
        assert(assembly_propose(assembly, routes[i][0], routes[i][1],
                                ASSEMBLY_EVIDENCE_DESCRIPTOR,
                                ++tick) == ASSEMBLY_OK);
    assert(assembly_corroborate(assembly, "router", "scheduler",
                                ASSEMBLY_EVIDENCE_SEED, ++tick) ==
           ASSEMBLY_OK);
    assert(assembly_corroborate(assembly, "router", "reactor",
                                ASSEMBLY_EVIDENCE_SEED, ++tick) ==
           ASSEMBLY_OK);
    assert(assembly_record_exchange(assembly, "kernel", "cognition",
                                    true, ++tick) == ASSEMBLY_OK);
    assert(assembly_record_exchange(assembly, "cognition",
                                    "knowledge_graph", true, ++tick) ==
           ASSEMBLY_OK);
    memset(router, 0, sizeof(*router));
    assert(router_learn(router, "memory", "router", "MSG_NOTIFY") == 1);
}

static void assert_gates(const EmergenceYieldReport* rep) {
    assert(rep->emergence_claimed == 0);
    assert(rep->requires_sandbox == 1);
    assert(rep->requires_heldout == 1);
    assert(rep->promotes == 0);
    assert(rep->knowledge_accepted == 0);
}

int main(void) {
    Assembly assembly;
    RouterState router;
    build_records(&assembly, &router);

    static EmergenceYieldReport rep;
    assert(emergence_yield_measure(&assembly, &router, NULL, &rep) ==
           EMERGENCE_YIELD_OK);
    assert(rep.abstained == 0);
    /* Yield verbatim from assembly_stats. */
    AssemblyStats stats;
    assembly_stats(&assembly, &stats);
    assert(rep.assembly.formed == stats.formed);
    assert(rep.assembly.stable == stats.stable);
    assert(rep.assembly.yield_per_mille == stats.yield_per_mille);
    assert(rep.assembly.formed == 7);
    assert(rep.assembly.stable == 4);
    /* Continuous + twin + null all reported, margin arithmetic. */
    assert(rep.population.nodes == 8);
    assert(rep.population.router_records_present == 1);
    assert(rep.null_margin_per_mille ==
           rep.continuous_score_per_mille -
               rep.null_continuous_score_per_mille);
    assert(rep.threshold_twin_score_per_mille == 0 ||
           rep.threshold_twin_score_per_mille == 1000);
    assert(rep.config.steps == 21);
    assert(rep.config.giant_threshold_per_mille == 500);
    assert_gates(&rep);
    if (rep.candidate_found) {
        assert(rep.seed.status == EMERGENCE_RSI_SEED_CANDIDATE_ONLY);
        assert(rep.seed.requires_sandbox == 1);
        assert(rep.seed.requires_heldout == 1);
        assert(rep.seed.promotes == 0);
        assert(rep.seed.knowledge_accepted == 0);
        assert(rep.seed.member_count >= 2);
        /* Members map back to real module names. */
        for (size_t i = 0; i < rep.seed.member_count; i++)
            assert(emergence_population_name(
                       &rep.population, rep.seed.member_ids[i]) !=
                   NULL);
    } else {
        assert(rep.seed.status == EMERGENCE_RSI_SEED_NONE);
    }

    /* Deterministic: same records, same measurement. */
    static EmergenceYieldReport again;
    assert(emergence_yield_measure(&assembly, &router, NULL, &again) ==
           EMERGENCE_YIELD_OK);
    assert(again.continuous_score_per_mille ==
           rep.continuous_score_per_mille);
    assert(again.null_continuous_score_per_mille ==
           rep.null_continuous_score_per_mille);
    assert(again.candidate_found == rep.candidate_found);

    /* NULL router is reported, not hidden. */
    assert(emergence_yield_measure(&assembly, NULL, NULL, &again) ==
           EMERGENCE_YIELD_OK);
    assert(again.population.router_records_present == 0);

    /* Abstention: one node, yield only, no invented score. */
    Assembly lone;
    assert(assembly_init(&lone) == ASSEMBLY_OK);
    assert(assembly_add_node(&lone, "only", false) == ASSEMBLY_OK);
    assert(emergence_yield_measure(&lone, NULL, NULL, &again) ==
           EMERGENCE_YIELD_ABSTAINED);
    assert(again.abstained == 1);
    assert(again.continuous_score_per_mille == 0);
    assert(again.candidate_found == 0);
    assert_gates(&again);

    /* Abstention: nodes but nothing interacting (zero gain). */
    Assembly idle;
    assert(assembly_init(&idle) == ASSEMBLY_OK);
    assert(assembly_add_node(&idle, "a", false) == ASSEMBLY_OK);
    assert(assembly_add_node(&idle, "b", false) == ASSEMBLY_OK);
    assert(emergence_yield_measure(&idle, NULL, NULL, &again) ==
           EMERGENCE_YIELD_ABSTAINED);
    assert(again.assembly.yield_per_mille == 0);
    assert_gates(&again);

    /* Fail-closed: NULL inputs, out untouched; bad config. */
    memset(&again, 0x5A, sizeof(again));
    assert(emergence_yield_measure(NULL, NULL, NULL, &again) ==
           EMERGENCE_YIELD_ERR_INVALID);
    assert(((unsigned char*)&again)[0] == 0x5A);
    assert(emergence_yield_measure(&assembly, NULL, NULL, NULL) ==
           EMERGENCE_YIELD_ERR_INVALID);
    EmergenceRsiConfig bad = {1, 7u, 50, 25, 500}; /* steps < 2 */
    assert(emergence_yield_measure(&assembly, NULL, &bad, &again) ==
           EMERGENCE_YIELD_ERR_INVALID);
    assert(((unsigned char*)&again)[0] == 0x5A);

    /* Corrupt record: bond to unknown endpoint fails closed. */
    Assembly corrupt = assembly;
    memcpy(corrupt.bonds[0].b, "ghost", 6);
    assert(emergence_yield_measure(&corrupt, NULL, NULL, &again) ==
           EMERGENCE_YIELD_ERR_INVALID);
    assert(((unsigned char*)&again)[0] == 0x5A);

    printf("test_emergence_yield: OK\n");
    return 0;
}
