#include <assert.h>
#include <stdio.h>
#include <string.h>

#include "../assembly.h"
#include "../emergence_population.h"
#include "../router.h"

/* Real records only: bonds formed/corroborated/exchanged through the
 * assembly API, routes learned through router_learn. No synthetic
 * population numbers are fed to the builder. */
static void build_records(Assembly* assembly, RouterState* router) {
    assert(assembly_init(assembly) == ASSEMBLY_OK);
    const char* names[] = {"router", "scheduler", "reactor", "kernel",
                           "cognition", "knowledge_graph", "learning",
                           "memory"};
    for (size_t i = 0; i < sizeof(names) / sizeof(names[0]); i++)
        assert(assembly_add_node(assembly, names[i], i < 2) == ASSEMBLY_OK);

    /* Declared-route bonds (descriptor evidence), seed bonds also
     * corroborated to STABLE, mirroring the harness feed. */
    const char* routes[][2] = {{"router", "scheduler"},
                               {"router", "reactor"},
                               {"scheduler", "kernel"},
                               {"kernel", "cognition"},
                               {"cognition", "knowledge_graph"},
                               {"knowledge_graph", "learning"},
                               {"learning", "memory"}};
    uint64_t tick = 0;
    for (size_t i = 0; i < sizeof(routes) / sizeof(routes[0]); i++) {
        assert(assembly_propose(assembly, routes[i][0], routes[i][1],
                                ASSEMBLY_EVIDENCE_DESCRIPTOR,
                                ++tick) == ASSEMBLY_OK);
    }
    assert(assembly_corroborate(assembly, "router", "scheduler",
                                ASSEMBLY_EVIDENCE_SEED, ++tick) ==
           ASSEMBLY_OK);
    assert(assembly_corroborate(assembly, "router", "reactor",
                                ASSEMBLY_EVIDENCE_SEED, ++tick) ==
           ASSEMBLY_OK);
    /* Observed exchanges corroborate two more bonds to STABLE. */
    assert(assembly_record_exchange(assembly, "kernel", "cognition", true,
                                    ++tick) == ASSEMBLY_OK);
    assert(assembly_record_exchange(assembly, "cognition",
                                    "knowledge_graph", true, ++tick) ==
           ASSEMBLY_OK);

    memset(router, 0, sizeof(*router));
    /* Learned route with no bond: adds an edge. */
    assert(router_learn(router, "memory", "router", "MSG_NOTIFY") == 1);
    assert(router_learn(router, "memory", "router", "MSG_NOTIFY") == 0);
    /* Learned route over an existing bond: strengthens it. */
    assert(router_learn(router, "learning", "memory", "MSG_NOTIFY") == 1);
    /* Unknown endpoint: skipped and counted, no node invented. */
    assert(router_learn(router, "memory", "nonexistent", "MSG_NOTIFY") ==
           1);
    /* Explicit policy rule: skipped and counted. */
    assert(router_allow(router, "router", "memory", "MSG_NOTIFY", 1, 0) >=
           0);
}

int main(void) {
    Assembly assembly;
    RouterState router;
    build_records(&assembly, &router);

    EmergenceRsi population;
    EmergencePopulationReport report;
    assert(emergence_population_build(&assembly, &router, &population,
                                      &report) == EMERGENCE_POP_OK);
    assert(report.nodes == 8);
    assert(report.bond_edges == 7);
    assert(report.stable_bonds == 4);
    assert(report.provisional_bonds == 3);
    assert(report.route_edges_added == 1);
    assert(report.route_edges_strengthened == 1);
    assert(report.routes_skipped_unknown == 1);
    assert(report.routes_skipped_policy == 1);
    assert(report.router_records_present == 1);
    assert(report.total_gain_per_mille > 0);
    /* Gates constant. */
    assert(report.requires_sandbox == 1);
    assert(report.requires_heldout == 1);
    assert(report.promotes == 0);
    assert(report.knowledge_accepted == 0);
    assert(strcmp(emergence_population_name(&report, 1), "router") == 0);
    assert(emergence_population_name(&report, 99) == NULL);
    assert(emergence_population_name(NULL, 1) == NULL);

    EmergenceRsiStats stats;
    emergence_rsi_stats(&population, &stats);
    assert(stats.nodes == 8);
    assert(stats.edges == 8); /* 7 bonds + 1 learned route */

    /* Deterministic: rebuilding yields identical population. */
    EmergenceRsi again;
    EmergencePopulationReport again_report;
    assert(emergence_population_build(&assembly, &router, &again,
                                      &again_report) == EMERGENCE_POP_OK);
    assert(memcmp(population.nodes, again.nodes,
                  sizeof(population.nodes)) == 0);
    assert(memcmp(population.edges, again.edges,
                  sizeof(population.edges)) == 0);

    /* Sweep over the real-record population: candidate or not, the
     * seed gates are constant and nothing promotes. */
    EmergenceRsiConfig config = {21, 12345u, 1, 0, 500};
    EmergenceRsiSweep sweep;
    assert(emergence_rsi_sweep(&population, &config, &sweep) ==
           EMERGENCE_RSI_OK);
    assert(sweep.node_count == 8 && sweep.edge_count == 8);
    for (size_t i = 0; i < sweep.step_count; i++) {
        assert(sweep.steps[i].active_edges +
                   sweep.steps[i].inactive_edges ==
               sweep.edge_count);
        assert(sweep.steps[i].giant_nodes + sweep.steps[i].rest_nodes ==
               sweep.node_count);
    }
    if (sweep.candidate_found) {
        assert(sweep.seed.requires_sandbox == 1);
        assert(sweep.seed.requires_heldout == 1);
        assert(sweep.seed.promotes == 0);
        assert(sweep.seed.knowledge_accepted == 0);
        for (size_t i = 0; i < sweep.seed.member_count; i++)
            assert(emergence_population_name(
                       &report, sweep.seed.member_ids[i]) != NULL);
    }

    /* Router absent is reported, bonds still populate. */
    assert(emergence_population_build(&assembly, NULL, &population,
                                      &report) == EMERGENCE_POP_OK);
    assert(report.router_records_present == 0);
    assert(report.route_edges_added == 0);
    emergence_rsi_stats(&population, &stats);
    assert(stats.edges == 7);

    /* Fail-closed: outputs untouched on invalid input. */
    EmergenceRsi sentinel;
    EmergencePopulationReport sentinel_report;
    memset(&sentinel, 0xA5, sizeof(sentinel));
    memset(&sentinel_report, 0x5A, sizeof(sentinel_report));
    EmergenceRsi before = sentinel;
    EmergencePopulationReport before_report = sentinel_report;
    assert(emergence_population_build(NULL, &router, &sentinel,
                                      &sentinel_report) ==
           EMERGENCE_POP_ERR_INVALID);
    Assembly tiny;
    assert(assembly_init(&tiny) == ASSEMBLY_OK);
    assert(assembly_add_node(&tiny, "solo", false) == ASSEMBLY_OK);
    assert(emergence_population_build(&tiny, NULL, &sentinel,
                                      &sentinel_report) ==
           EMERGENCE_POP_ERR_INVALID);
    /* Corrupted bond endpoint: not found, untouched. */
    Assembly broken = assembly;
    strcpy(broken.bonds[0].b, "ghost");
    assert(emergence_population_build(&broken, NULL, &sentinel,
                                      &sentinel_report) ==
           EMERGENCE_POP_ERR_NOT_FOUND);
    assert(memcmp(&sentinel, &before, sizeof(sentinel)) == 0);
    assert(memcmp(&sentinel_report, &before_report,
                  sizeof(sentinel_report)) == 0);

    printf("test_emergence_population: OK (nodes=%zu edges=%zu "
           "stable=%zu candidate=%d)\n",
           report.nodes, stats.edges, report.stable_bonds,
           sweep.candidate_found ? 1 : 0);
    return 0;
}
