#include "emergence_rsi.h"

#include <string.h>

#include "memory_safety.h"

/* Union-find over node indices, rebuilt per density step. Bounded
 * population (128 nodes, 2048 edges, 101 steps) keeps this trivially
 * cheap and allocation-free. */

static int find_root(int* parent, int x) {
    int root = x;
    while (parent[root] != root) {
        root = parent[root];
    }
    while (parent[x] != root) {
        int next = parent[x];
        parent[x] = root;
        x = next;
    }
    return root;
}

static int node_index(const EmergenceRsi* population, int id) {
    size_t i;
    for (i = 0; i < population->node_count; i++) {
        if (population->nodes[i].id == id) {
            return (int)i;
        }
    }
    return -1;
}

int emergence_rsi_init(EmergenceRsi* population) {
    if (population == NULL) {
        return EMERGENCE_RSI_ERR_INVALID;
    }
    memset(population, 0, sizeof(*population));
    return EMERGENCE_RSI_OK;
}

int emergence_rsi_add_node(EmergenceRsi* population, int id,
                           int gain_per_mille) {
    if (population == NULL || id <= 0 || gain_per_mille < 0 ||
        gain_per_mille > 1000) {
        if (population != NULL) {
            population->rejected_inputs++;
        }
        return EMERGENCE_RSI_ERR_INVALID;
    }
    if (node_index(population, id) >= 0) {
        population->rejected_inputs++;
        return EMERGENCE_RSI_ERR_DUPLICATE;
    }
    if (population->node_count >= EMERGENCE_RSI_MAX_NODES) {
        population->rejected_inputs++;
        return EMERGENCE_RSI_ERR_FULL;
    }
    population->nodes[population->node_count].id = id;
    population->nodes[population->node_count].gain_per_mille = gain_per_mille;
    population->node_count++;
    return EMERGENCE_RSI_OK;
}

int emergence_rsi_add_edge(EmergenceRsi* population, int a, int b,
                           int threshold_per_mille) {
    size_t i;
    int lo;
    int hi;
    if (population == NULL || a <= 0 || b <= 0 || a == b ||
        threshold_per_mille < 0 || threshold_per_mille > 1000) {
        if (population != NULL) {
            population->rejected_inputs++;
        }
        return EMERGENCE_RSI_ERR_INVALID;
    }
    if (node_index(population, a) < 0 || node_index(population, b) < 0) {
        population->rejected_inputs++;
        return EMERGENCE_RSI_ERR_NOT_FOUND;
    }
    lo = a < b ? a : b;
    hi = a < b ? b : a;
    for (i = 0; i < population->edge_count; i++) {
        if (population->edges[i].a == lo && population->edges[i].b == hi) {
            population->rejected_inputs++;
            return EMERGENCE_RSI_ERR_DUPLICATE;
        }
    }
    if (population->edge_count >= EMERGENCE_RSI_MAX_EDGES) {
        population->rejected_inputs++;
        return EMERGENCE_RSI_ERR_FULL;
    }
    population->edges[population->edge_count].a = lo;
    population->edges[population->edge_count].b = hi;
    population->edges[population->edge_count].threshold_per_mille =
        threshold_per_mille;
    population->edge_count++;
    return EMERGENCE_RSI_OK;
}

/* Measure one density step for a given threshold assignment.
 * thresholds[i] is the activation threshold of edges[i]; the real
 * sweep passes the edges' own thresholds, the null passes the
 * shuffled permutation. Fills the accounting fields exactly. */
typedef struct {
    size_t active_edges;
    size_t components;
    size_t giant_nodes;
    int giant_root;
    int giant_fraction_per_mille;
    int continuous_score_per_mille;
} StepMeasure;

static void measure_step(const EmergenceRsi* population,
                         const int* thresholds, int density_per_mille,
                         int total_gain_per_mille, StepMeasure* out,
                         int* parent_out) {
    int parent[EMERGENCE_RSI_MAX_NODES];
    size_t comp_size[EMERGENCE_RSI_MAX_NODES];
    size_t i;
    size_t active = 0;
    size_t components = 0;
    size_t giant = 0;
    int giant_root = -1;
    int giant_min_id = 0;
    int64_t weighted = 0;

    for (i = 0; i < population->node_count; i++) {
        parent[i] = (int)i;
        comp_size[i] = 0;
    }
    for (i = 0; i < population->edge_count; i++) {
        int ra;
        int rb;
        if (thresholds[i] > density_per_mille) {
            continue;
        }
        active++;
        ra = find_root(parent, node_index(population,
                                          population->edges[i].a));
        rb = find_root(parent, node_index(population,
                                          population->edges[i].b));
        if (ra != rb) {
            /* Union by smaller index root: deterministic shape. */
            if (ra < rb) {
                parent[rb] = ra;
            } else {
                parent[ra] = rb;
            }
        }
    }
    for (i = 0; i < population->node_count; i++) {
        comp_size[find_root(parent, (int)i)]++;
    }
    for (i = 0; i < population->node_count; i++) {
        int root = find_root(parent, (int)i);
        weighted += (int64_t)population->nodes[i].gain_per_mille *
                    (int64_t)comp_size[root];
    }
    /* Giant component: largest; ties broken by the smallest member
     * id, so the member list is deterministic. */
    for (i = 0; i < population->node_count; i++) {
        int root = find_root(parent, (int)i);
        int id = population->nodes[i].id;
        if (comp_size[root] > giant ||
            (comp_size[root] == giant && giant_root >= 0 &&
             root != giant_root && id < giant_min_id)) {
            if (comp_size[root] > giant || root != giant_root) {
                giant = comp_size[root];
                giant_root = root;
                giant_min_id = id;
            }
        } else if (root == giant_root && id < giant_min_id) {
            giant_min_id = id;
        }
    }
    for (i = 0; i < population->node_count; i++) {
        if (parent[i] == (int)i) {
            components++;
        }
    }

    out->active_edges = active;
    out->components = components;
    out->giant_nodes = giant;
    out->giant_root = giant_root;
    out->giant_fraction_per_mille =
        (int)(giant * 1000u / population->node_count);
    /* Continuous score: gain weighted by component size, normalized
     * so a fully connected population scores 1000 and isolated
     * nodes score 1000 / node_count. Rises smoothly with merging. */
    out->continuous_score_per_mille = (int)(
        weighted * 1000 /
        ((int64_t)total_gain_per_mille * (int64_t)population->node_count));
    if (parent_out != NULL) {
        memcpy(parent_out, parent,
               population->node_count * sizeof(parent[0]));
    }
}

/* Build the shuffled-null threshold assignment: thresholds permuted
 * among edges in canonical (a, b) edge order with a seeded
 * Fisher-Yates shuffle, so insertion order cannot change the null. */
static void shuffled_thresholds(const EmergenceRsi* population,
                                uint32_t seed, int* out_thresholds) {
    size_t order[EMERGENCE_RSI_MAX_EDGES];
    int values[EMERGENCE_RSI_MAX_EDGES];
    size_t i;
    uint32_t state = seed == 0 ? 0x9e3779b9u : seed;

    for (i = 0; i < population->edge_count; i++) {
        order[i] = i;
    }
    /* Insertion sort by canonical (a, b); edges are stored a < b. */
    for (i = 1; i < population->edge_count; i++) {
        size_t key = order[i];
        size_t j = i;
        while (j > 0) {
            size_t prev = order[j - 1];
            if (population->edges[prev].a < population->edges[key].a ||
                (population->edges[prev].a == population->edges[key].a &&
                 population->edges[prev].b <= population->edges[key].b)) {
                break;
            }
            order[j] = prev;
            j--;
        }
        order[j] = key;
    }
    for (i = 0; i < population->edge_count; i++) {
        values[i] = population->edges[order[i]].threshold_per_mille;
    }
    for (i = population->edge_count; i > 1; i--) {
        size_t j;
        int tmp;
        state = state * 1664525u + 1013904223u;
        j = (size_t)(state % (uint32_t)i);
        tmp = values[i - 1];
        values[i - 1] = values[j];
        values[j] = tmp;
    }
    for (i = 0; i < population->edge_count; i++) {
        out_thresholds[order[i]] = values[i];
    }
}

static int config_valid(const EmergenceRsiConfig* config) {
    return config != NULL && config->steps >= 2 &&
           config->steps <= EMERGENCE_RSI_MAX_STEPS &&
           config->min_crossover_delta_per_mille >= 1 &&
           config->min_crossover_delta_per_mille <= 1000 &&
           config->min_null_margin_per_mille >= 0 &&
           config->min_null_margin_per_mille <= 1000 &&
           config->giant_threshold_per_mille >= 1 &&
           config->giant_threshold_per_mille <= 1000;
}

int emergence_rsi_sweep(EmergenceRsi* population,
                        const EmergenceRsiConfig* config,
                        EmergenceRsiSweep* out) {
    int real_thresholds[EMERGENCE_RSI_MAX_EDGES];
    int null_thresholds[EMERGENCE_RSI_MAX_EDGES];
    int total_gain = 0;
    size_t i;
    int step;
    int crossover_step = -1;
    int crossover_delta = 0;
    int max_delta_step = -1;
    int max_delta = 0;

    if (population == NULL || out == NULL || !config_valid(config) ||
        population->node_count < 2) {
        if (population != NULL) {
            population->rejected_inputs++;
        }
        return EMERGENCE_RSI_ERR_INVALID;
    }
    for (i = 0; i < population->node_count; i++) {
        total_gain += population->nodes[i].gain_per_mille;
    }
    if (total_gain <= 0) {
        population->rejected_inputs++;
        return EMERGENCE_RSI_ERR_INVALID;
    }

    for (i = 0; i < population->edge_count; i++) {
        real_thresholds[i] = population->edges[i].threshold_per_mille;
    }
    shuffled_thresholds(population, config->shuffle_seed, null_thresholds);

    memset(out, 0, sizeof(*out));
    out->step_count = (size_t)config->steps;
    out->node_count = population->node_count;
    out->edge_count = population->edge_count;
    out->total_gain_per_mille = total_gain;
    out->seed.status = EMERGENCE_RSI_SEED_NONE;
    out->seed.requires_sandbox = 1;
    out->seed.requires_heldout = 1;
    out->seed.promotes = 0;
    out->seed.knowledge_accepted = 0;

    for (step = 0; step < config->steps; step++) {
        EmergenceRsiStep* s = &out->steps[step];
        StepMeasure real;
        StepMeasure null_measure;
        int density = step * 1000 / (config->steps - 1);
        measure_step(population, real_thresholds, density, total_gain,
                     &real, NULL);
        measure_step(population, null_thresholds, density, total_gain,
                     &null_measure, NULL);
        s->density_per_mille = density;
        s->active_edges = real.active_edges;
        s->inactive_edges = population->edge_count - real.active_edges;
        s->components = real.components;
        s->giant_nodes = real.giant_nodes;
        s->rest_nodes = population->node_count - real.giant_nodes;
        s->giant_fraction_per_mille = real.giant_fraction_per_mille;
        s->continuous_score_per_mille = real.continuous_score_per_mille;
        s->threshold_twin_score_per_mille =
            real.giant_fraction_per_mille >=
                    config->giant_threshold_per_mille
                ? 1000
                : 0;
        s->null_active_edges = null_measure.active_edges;
        s->null_giant_nodes = null_measure.giant_nodes;
        s->null_giant_fraction_per_mille =
            null_measure.giant_fraction_per_mille;
        s->null_continuous_score_per_mille =
            null_measure.continuous_score_per_mille;
        if (step > 0) {
            int delta = s->continuous_score_per_mille -
                        out->steps[step - 1].continuous_score_per_mille;
            if (delta > max_delta) {
                max_delta = delta;
                max_delta_step = step;
            }
        }
        if (crossover_step < 0 &&
            s->giant_fraction_per_mille >=
                config->giant_threshold_per_mille) {
            crossover_step = step;
            crossover_delta =
                step > 0 ? s->continuous_score_per_mille -
                               out->steps[step - 1]
                                   .continuous_score_per_mille
                         : 0;
        }
    }
    out->crossover_step = crossover_step;
    out->max_delta_step = max_delta_step;
    out->max_continuous_delta_per_mille = max_delta;
    population->sweeps_run++;

    /* Candidate gates, all pre-registered in the config, judged at
     * the crossover step (first giant-fraction crossing): the
     * continuous rise in that step must clear the delta floor, and
     * the continuous score must beat the shuffled null by the
     * margin. A crossover at step 0 has delta 0 and never
     * candidates: structure present at zero density is not a
     * density-driven crossover. The threshold twin
     * is reported, never a gate: a jump that exists only in the
     * twin is a metric artifact, not a candidate. */
    if (crossover_step > 0 &&
        crossover_delta >= config->min_crossover_delta_per_mille) {
        const EmergenceRsiStep* s = &out->steps[crossover_step];
        int null_margin = s->continuous_score_per_mille -
                          s->null_continuous_score_per_mille;
        if (s->giant_fraction_per_mille >=
                config->giant_threshold_per_mille &&
            null_margin >= config->min_null_margin_per_mille) {
            EmergenceRsiSeed* seed = &out->seed;
            StepMeasure real;
            int parent[EMERGENCE_RSI_MAX_NODES];
            size_t m = 0;
            measure_step(population, real_thresholds,
                         s->density_per_mille, total_gain, &real, parent);
            seed->status = EMERGENCE_RSI_SEED_CANDIDATE_ONLY;
            safe_strcpy(seed->suggested_target,
                        "emergence-micro-proposal-bundle",
                        sizeof(seed->suggested_target));
            seed->crossover_density_per_mille = s->density_per_mille;
            seed->giant_fraction_per_mille = s->giant_fraction_per_mille;
            seed->continuous_score_per_mille =
                s->continuous_score_per_mille;
            seed->continuous_delta_per_mille = crossover_delta;
            seed->threshold_twin_score_per_mille =
                s->threshold_twin_score_per_mille;
            seed->null_giant_fraction_per_mille =
                s->null_giant_fraction_per_mille;
            seed->null_continuous_score_per_mille =
                s->null_continuous_score_per_mille;
            seed->null_margin_per_mille = null_margin;
            for (i = 0; i < population->node_count; i++) {
                if (find_root(parent, (int)i) == real.giant_root) {
                    seed->member_ids[m++] = population->nodes[i].id;
                }
            }
            /* Member ids in ascending order, insertion sort. */
            for (i = 1; i < m; i++) {
                int key = seed->member_ids[i];
                size_t j = i;
                while (j > 0 && seed->member_ids[j - 1] > key) {
                    seed->member_ids[j] = seed->member_ids[j - 1];
                    j--;
                }
                seed->member_ids[j] = key;
            }
            seed->member_count = m;
            out->candidate_found = true;
            population->candidates_emitted++;
        }
    }
    return EMERGENCE_RSI_OK;
}

void emergence_rsi_stats(const EmergenceRsi* population,
                         EmergenceRsiStats* out) {
    if (out == NULL) {
        return;
    }
    memset(out, 0, sizeof(*out));
    if (population == NULL) {
        return;
    }
    out->nodes = population->node_count;
    out->edges = population->edge_count;
    out->sweeps_run = population->sweeps_run;
    out->candidates_emitted = population->candidates_emitted;
    out->rejected_inputs = population->rejected_inputs;
}

const char* emergence_rsi_seed_status_name(EmergenceRsiSeedStatus status) {
    switch (status) {
        case EMERGENCE_RSI_SEED_NONE:
            return "none";
        case EMERGENCE_RSI_SEED_CANDIDATE_ONLY:
            return "candidate-only";
        default:
            return "unknown";
    }
}
