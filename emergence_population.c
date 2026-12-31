#include "emergence_population.h"

#include <string.h>

static int clamp_per_mille(int value) {
    if (value < 0) return 0;
    if (value > 1000) return 1000;
    return value;
}

static int find_node(const Assembly* assembly, const char* name) {
    for (size_t i = 0; i < assembly->node_count; i++) {
        if (strcmp(assembly->nodes[i].name, name) == 0) return (int)i;
    }
    return -1;
}

static int evidence_classes(unsigned mask) {
    int count = 0;
    while (mask != 0) {
        count += (int)(mask & 1u);
        mask >>= 1;
    }
    return count;
}

/* Derived gain statistic; see header. Not measured capability. */
static int node_gain(const Assembly* assembly, size_t index) {
    const char* name = assembly->nodes[index].name;
    int stable_degree = 0;
    int other_degree = 0;
    unsigned successes = 0;
    for (size_t i = 0; i < assembly->bond_count; i++) {
        const AssemblyBond* bond = &assembly->bonds[i];
        if (strcmp(bond->a, name) != 0 && strcmp(bond->b, name) != 0)
            continue;
        if (bond->state == ASSEMBLY_BOND_STABLE)
            stable_degree++;
        else
            other_degree++;
        successes += bond->successes;
    }
    if (successes > 20) successes = 20;
    int gain = 100 * stable_degree + 25 * other_degree +
               10 * (int)successes +
               (assembly->nodes[index].seed ? 50 : 0);
    return clamp_per_mille(gain);
}

static int bond_threshold(const AssemblyBond* bond) {
    int threshold = 1000 - bond->strength;
    threshold -= 50 * evidence_classes(bond->evidence_mask);
    if (bond->state == ASSEMBLY_BOND_STABLE) threshold -= 200;
    if (bond->state == ASSEMBLY_BOND_WEAKENING) threshold += 200;
    return clamp_per_mille(threshold);
}

static EmergenceRsiEdge* find_edge(EmergenceRsi* population, int a,
                                   int b) {
    if (a > b) {
        int tmp = a;
        a = b;
        b = tmp;
    }
    for (size_t i = 0; i < population->edge_count; i++) {
        if (population->edges[i].a == a && population->edges[i].b == b)
            return &population->edges[i];
    }
    return NULL;
}

int emergence_population_build(const Assembly* assembly,
                               const RouterState* router,
                               EmergenceRsi* population,
                               EmergencePopulationReport* report) {
    if (!assembly || !population || !report)
        return EMERGENCE_POP_ERR_INVALID;
    if (assembly->node_count < 2 ||
        assembly->node_count > EMERGENCE_RSI_MAX_NODES ||
        assembly->node_count > ASSEMBLY_MAX_NODES ||
        assembly->bond_count > ASSEMBLY_MAX_BONDS)
        return EMERGENCE_POP_ERR_INVALID;
    if (router &&
        (router->rule_count < 0 || router->rule_count > ROUTER_MAX_RULES))
        return EMERGENCE_POP_ERR_INVALID;

    for (size_t i = 0; i < assembly->node_count; i++) {
        if (assembly->nodes[i].name[0] == '\0')
            return EMERGENCE_POP_ERR_INVALID;
        for (size_t j = i + 1; j < assembly->node_count; j++) {
            if (strcmp(assembly->nodes[i].name,
                       assembly->nodes[j].name) == 0)
                return EMERGENCE_POP_ERR_DUPLICATE;
        }
    }

    EmergenceRsi built;
    EmergencePopulationReport built_report;
    memset(&built_report, 0, sizeof(built_report));
    if (emergence_rsi_init(&built) != EMERGENCE_RSI_OK)
        return EMERGENCE_POP_ERR_INVALID;

    for (size_t i = 0; i < assembly->node_count; i++) {
        int gain = node_gain(assembly, i);
        if (emergence_rsi_add_node(&built, (int)i + 1, gain) !=
            EMERGENCE_RSI_OK)
            return EMERGENCE_POP_ERR_INVALID;
        memcpy(built_report.names[i], assembly->nodes[i].name,
               ASSEMBLY_NAME_MAX);
        built_report.total_gain_per_mille += gain;
    }
    built_report.nodes = assembly->node_count;

    for (size_t i = 0; i < assembly->bond_count; i++) {
        const AssemblyBond* bond = &assembly->bonds[i];
        if (bond->strength < 0 || bond->strength > ASSEMBLY_STRENGTH_MAX)
            return EMERGENCE_POP_ERR_INVALID;
        if (bond->state != ASSEMBLY_BOND_PROVISIONAL &&
            bond->state != ASSEMBLY_BOND_STABLE &&
            bond->state != ASSEMBLY_BOND_WEAKENING)
            return EMERGENCE_POP_ERR_INVALID;
        int a = find_node(assembly, bond->a);
        int b = find_node(assembly, bond->b);
        if (a < 0 || b < 0) return EMERGENCE_POP_ERR_NOT_FOUND;
        if (a == b) return EMERGENCE_POP_ERR_INVALID;
        int rc = emergence_rsi_add_edge(&built, a + 1, b + 1,
                                        bond_threshold(bond));
        if (rc == EMERGENCE_RSI_ERR_DUPLICATE)
            return EMERGENCE_POP_ERR_DUPLICATE;
        if (rc == EMERGENCE_RSI_ERR_FULL) return EMERGENCE_POP_ERR_FULL;
        if (rc != EMERGENCE_RSI_OK) return EMERGENCE_POP_ERR_INVALID;
        built_report.bond_edges++;
        if (bond->state == ASSEMBLY_BOND_STABLE)
            built_report.stable_bonds++;
        else if (bond->state == ASSEMBLY_BOND_WEAKENING)
            built_report.weakening_bonds++;
        else
            built_report.provisional_bonds++;
    }

    built_report.router_records_present = router != NULL;
    if (router) {
        for (int i = 0; i < router->rule_count; i++) {
            const RouterRule* rule = &router->rules[i];
            if (!rule->learned || !rule->allowed || rule->advisory_only) {
                built_report.routes_skipped_policy++;
                continue;
            }
            if (strcmp(rule->source, rule->target) == 0) {
                built_report.routes_skipped_self++;
                continue;
            }
            int a = find_node(assembly, rule->source);
            int b = find_node(assembly, rule->target);
            if (a < 0 || b < 0) {
                built_report.routes_skipped_unknown++;
                continue;
            }
            EmergenceRsiEdge* edge = find_edge(&built, a + 1, b + 1);
            if (edge) {
                edge->threshold_per_mille =
                    clamp_per_mille(edge->threshold_per_mille - 100);
                built_report.route_edges_strengthened++;
                continue;
            }
            int refcount = rule->refcount;
            if (refcount < 0) refcount = 0;
            if (refcount > 5) refcount = 5;
            int rc = emergence_rsi_add_edge(
                &built, a + 1, b + 1, clamp_per_mille(800 - 100 * refcount));
            if (rc == EMERGENCE_RSI_ERR_FULL)
                return EMERGENCE_POP_ERR_FULL;
            if (rc != EMERGENCE_RSI_OK) return EMERGENCE_POP_ERR_INVALID;
            built_report.route_edges_added++;
        }
    }

    built_report.requires_sandbox = 1;
    built_report.requires_heldout = 1;
    built_report.promotes = 0;
    built_report.knowledge_accepted = 0;

    *population = built;
    *report = built_report;
    return EMERGENCE_POP_OK;
}

const char* emergence_population_name(
    const EmergencePopulationReport* report, int id) {
    if (!report || id < 1 || (size_t)id > report->nodes) return NULL;
    return report->names[id - 1];
}
