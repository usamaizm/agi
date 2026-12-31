#include "emergence_yield.h"

#include <string.h>

void emergence_yield_default_config(EmergenceRsiConfig* config) {
    if (!config) return;
    memset(config, 0, sizeof(*config));
    config->steps = 21;
    config->shuffle_seed = 0xA61u;
    config->min_crossover_delta_per_mille = 50;
    config->min_null_margin_per_mille = 25;
    config->giant_threshold_per_mille = 500;
}

static void fill_gates(EmergenceYieldReport* report) {
    report->emergence_claimed = 0;
    report->requires_sandbox = 1;
    report->requires_heldout = 1;
    report->promotes = 0;
    report->knowledge_accepted = 0;
}

int emergence_yield_measure(const Assembly* assembly,
                            const RouterState* router,
                            const EmergenceRsiConfig* config,
                            EmergenceYieldReport* out) {
    if (!assembly || !out) return EMERGENCE_YIELD_ERR_INVALID;
    if (assembly->node_count > ASSEMBLY_MAX_NODES ||
        assembly->bond_count > ASSEMBLY_MAX_BONDS)
        return EMERGENCE_YIELD_ERR_INVALID;

    EmergenceYieldReport report;
    memset(&report, 0, sizeof(report));
    if (config)
        report.config = *config;
    else
        emergence_yield_default_config(&report.config);
    assembly_stats(assembly, &report.assembly);
    report.crossover_step = -1;
    report.crossover_density_per_mille = -1;
    fill_gates(&report);

    /* Too little structure to measure: abstain with yield only. */
    if (assembly->node_count < 2) {
        report.abstained = 1;
        *out = report;
        return EMERGENCE_YIELD_ABSTAINED;
    }

    EmergenceRsi population;
    if (emergence_population_build(assembly, router, &population,
                                   &report.population) !=
        EMERGENCE_POP_OK)
        return EMERGENCE_YIELD_ERR_INVALID;

    if (report.population.total_gain_per_mille <= 0) {
        report.abstained = 1;
        *out = report;
        return EMERGENCE_YIELD_ABSTAINED;
    }

    EmergenceRsiSweep sweep;
    if (emergence_rsi_sweep(&population, &report.config, &sweep) !=
        EMERGENCE_RSI_OK)
        return EMERGENCE_YIELD_ERR_INVALID;

    size_t summary = sweep.crossover_step >= 0
                         ? (size_t)sweep.crossover_step
                         : sweep.step_count - 1;
    const EmergenceRsiStep* step = &sweep.steps[summary];
    report.crossover_step = sweep.crossover_step;
    if (sweep.crossover_step >= 0)
        report.crossover_density_per_mille = step->density_per_mille;
    report.giant_fraction_per_mille = step->giant_fraction_per_mille;
    report.continuous_score_per_mille =
        step->continuous_score_per_mille;
    report.continuous_delta_per_mille =
        summary > 0 ? step->continuous_score_per_mille -
                          sweep.steps[summary - 1]
                              .continuous_score_per_mille
                    : 0;
    report.threshold_twin_score_per_mille =
        step->threshold_twin_score_per_mille;
    report.null_giant_fraction_per_mille =
        step->null_giant_fraction_per_mille;
    report.null_continuous_score_per_mille =
        step->null_continuous_score_per_mille;
    report.null_margin_per_mille =
        step->continuous_score_per_mille -
        step->null_continuous_score_per_mille;
    report.max_continuous_delta_per_mille =
        sweep.max_continuous_delta_per_mille;
    report.candidate_found = sweep.candidate_found ? 1 : 0;
    report.seed = sweep.seed;
    /* Candidate only, whatever the sweep found. */
    fill_gates(&report);

    *out = report;
    return EMERGENCE_YIELD_OK;
}
