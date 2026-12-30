#include "evolve.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

static EvolveState evolve_state = {0};

static int evolve_unit_or_unreported(float value) {
    return value == -1.0f ||
           (isfinite(value) && value >= 0.0f && value <= 1.0f);
}

static int evolve_counts_valid(const EvolveState* e) {
    return e->population_size >= 0 &&
           e->population_size <= POPULATION_SIZE &&
           e->generation >= 0 && e->total_evaluations >= 0 &&
           e->stagnant_generations >= 0 && e->evolve_interval >= 0;
}

void evolve_init(void* state_) {
    EvolveState* e = (EvolveState*)state_;
    if (!e) return;
    memset(e, 0, sizeof(*e));
    e->mutation_rate = -1.0f;  /* unreported */
    e->crossover_rate = -1.0f; /* unreported */
    e->avg_fitness = -1.0f;    /* unreported */
    e->best_fitness_ever = -1.0f; /* unreported */
}

void evolve_run(void* state_) {
    /* Ticking evolves nothing; automatic self-modification
     * remains disabled. */
    (void)state_;
}

void evolve_cleanup(void* state_) {
    evolve_init(state_);
}

Individual* evolve_get_best(EvolveState* e) {
    if (!e || !evolve_counts_valid(e) || e->population_size == 0) {
        return NULL;
    }
    Individual* best = &e->population[0];
    for (int i = 1; i < e->population_size; i++) {
        if (e->population[i].fitness > best->fitness) {
            best = &e->population[i];
        }
    }
    return best;
}

Individual* evolve_get_current(EvolveState* e) {
    if (!e || !evolve_counts_valid(e) || e->generation == 0 ||
        e->population_size == 0) {
        return NULL;
    }
    return &e->population[e->generation % e->population_size];
}

void evolve_evaluate(EvolveState* e, int individual_index,
                     float fitness) {
    if (!e || !evolve_counts_valid(e) || individual_index < 0 ||
        individual_index >= e->population_size ||
        !isfinite(fitness) || fitness < 0.0f || fitness > 1.0f) {
        return;
    }
    e->population[individual_index].fitness = fitness;
    e->total_evaluations++;
    if (e->best_fitness_ever < 0.0f ||
        fitness > e->best_fitness_ever) {
        e->best_fitness_ever = fitness;
        e->best_individual = e->population[individual_index];
    }
}

void evolve_select(EvolveState* e) {
    if (!e || !evolve_counts_valid(e)) return;
    for (int i = 0; i < e->population_size - 1; i++) {
        for (int j = i + 1; j < e->population_size; j++) {
            if (e->population[i].fitness <
                e->population[j].fitness) {
                Individual temp = e->population[i];
                e->population[i] = e->population[j];
                e->population[j] = temp;
            }
        }
    }
}

static float evolve_random_unit(void) {
    return (float)rand() / (float)RAND_MAX;
}

static float evolve_clamp(float value, float lo, float hi) {
    if (value < lo) return lo;
    if (value > hi) return hi;
    return value;
}

void evolve_crossover(EvolveState* e) {
    if (!e || !evolve_counts_valid(e) ||
        e->crossover_rate < 0.0f) {
        return;
    }
    for (int i = 2; i < e->population_size; i += 2) {
        if (evolve_random_unit() < e->crossover_rate) {
            int crossover_point = rand() % GENE_COUNT;
            for (int j = 0; j < crossover_point; j++) {
                float temp = e->population[i].genes[j];
                e->population[i].genes[j] =
                    e->population[i - 1].genes[j];
                e->population[i - 1].genes[j] = temp;
            }
            float temp_cur = e->population[i].curiosity;
            e->population[i].curiosity =
                e->population[i - 1].curiosity;
            e->population[i - 1].curiosity = temp_cur;
            float temp_lr = e->population[i].learning_rate;
            e->population[i].learning_rate =
                e->population[i - 1].learning_rate;
            e->population[i - 1].learning_rate = temp_lr;
        }
    }
}

void evolve_mutate(EvolveState* e) {
    if (!e || !evolve_counts_valid(e) || e->mutation_rate < 0.0f) {
        return;
    }
    float rate = e->mutation_rate;
    if (e->stagnant_generations > 5) {
        rate = evolve_clamp(
            rate * (1.0f + (float)e->stagnant_generations * 0.1f),
            0.0f, 0.5f);
    }
    for (int i = 2; i < e->population_size; i++) {
        for (int j = 0; j < GENE_COUNT; j++) {
            if (evolve_random_unit() < rate) {
                float strength = evolve_clamp(
                    0.1f + (float)e->stagnant_generations * 0.02f,
                    0.0f, 0.3f);
                float gaussian = 0.0f;
                for (int k = 0; k < 3; k++) {
                    gaussian += evolve_random_unit();
                }
                gaussian = (gaussian - 1.5f) * strength;
                e->population[i].genes[j] = evolve_clamp(
                    e->population[i].genes[j] + gaussian, 0.0f, 1.0f);
            }
        }
        if (evolve_random_unit() < rate) {
            float strength = evolve_clamp(
                0.05f + (float)e->stagnant_generations * 0.01f,
                0.0f, 0.15f);
            float gaussian = 0.0f;
            for (int k = 0; k < 3; k++) {
                gaussian += evolve_random_unit();
            }
            gaussian = (gaussian - 1.5f) * strength;
            e->population[i].curiosity = evolve_clamp(
                e->population[i].curiosity + gaussian, 0.1f, 1.0f);
        }
        if (evolve_random_unit() < rate) {
            float strength = evolve_clamp(
                0.01f + (float)e->stagnant_generations * 0.005f,
                0.0f, 0.05f);
            float gaussian = 0.0f;
            for (int k = 0; k < 3; k++) {
                gaussian += evolve_random_unit();
            }
            gaussian = (gaussian - 1.5f) * strength;
            e->population[i].learning_rate = evolve_clamp(
                e->population[i].learning_rate + gaussian,
                0.01f, 0.5f);
        }
        if (evolve_random_unit() < rate) {
            float strength = evolve_clamp(
                0.025f + (float)e->stagnant_generations * 0.005f,
                0.0f, 0.1f);
            float gaussian = 0.0f;
            for (int k = 0; k < 3; k++) {
                gaussian += evolve_random_unit();
            }
            gaussian = (gaussian - 1.5f) * strength;
            e->population[i].memory_decay = evolve_clamp(
                e->population[i].memory_decay + gaussian,
                0.5f, 0.99f);
        }
        if (evolve_random_unit() < rate) {
            float strength = evolve_clamp(
                0.02f + (float)e->stagnant_generations * 0.005f,
                0.0f, 0.1f);
            float gaussian = 0.0f;
            for (int k = 0; k < 3; k++) {
                gaussian += evolve_random_unit();
            }
            gaussian = (gaussian - 1.5f) * strength;
            e->population[i].reasoning_depth = evolve_clamp(
                e->population[i].reasoning_depth + gaussian,
                0.5f, 3.0f);
        }
    }
}

void evolve_next_generation(EvolveState* e) {
    if (!e || !evolve_counts_valid(e) || e->population_size == 0) {
        return;
    }
    evolve_select(e);
    float sum_fitness = 0.0f;
    for (int i = 0; i < e->population_size; i++) {
        sum_fitness += e->population[i].fitness;
    }
    e->avg_fitness = sum_fitness / (float)e->population_size;
    Individual* best = evolve_get_best(e);
    if (best && best->fitness <= e->best_individual.fitness) {
        e->stagnant_generations++;
    } else {
        e->stagnant_generations = 0;
    }
    e->population[0] = e->best_individual;
    if (e->population_size > 1) {
        e->population[1] = e->best_individual;
    }
    evolve_crossover(e);
    evolve_mutate(e);
    for (int i = 2; i < e->population_size; i++) {
        e->population[i].age = 0;
        e->population[i].birth_time = time(NULL);
    }
    e->generation++;
    e->last_evolution = time(NULL);
}

void evolve_collect_fitness(EvolveState* e, void* cog) {
    (void)e;
    (void)cog;
    /* Capability scores must come from an external,
     * reproducible benchmark. Counts, self-reported
     * appreciation, and unscored predictions are not valid
     * fitness signals. Use evolve_evaluate() with benchmark
     * results. */
}

void evolve_apply_genes(EvolveState* e, void* cog) {
    (void)e;
    (void)cog;
    /* Automatic mutation of live cognition is intentionally
     * disabled until candidate changes can be isolated,
     * tested, and rolled back. */
}

void evolve_enable_self_evolution(EvolveState* e, bool enable) {
    if (!e) return;
    /* Automatic self-modification remains disabled; external
     * benchmark and rollback gates are required. */
    e->self_evolve_enabled = false;
    (void)enable;
}


static int evolve_handle_command(const Message* msg) {
    if (!msg || msg->is_remote || msg->size != sizeof(EvolveCmdMsg)) return -1;
    EvolveCmdMsg p; memcpy(&p, msg->data, sizeof(p));
    if (p.magic != EVOLVE_CMD_MAGIC || !evolve_counts_valid(&evolve_state)) return -1;
    if (p.op == EVOLVE_CMD_EVALUATE) {
        if (p.index < 0 || p.index >= evolve_state.population_size || !isfinite(p.fitness) || p.fitness < 0.0f || p.fitness > 1.0f) return -1;
        long before = evolve_state.total_evaluations;
        evolve_evaluate(&evolve_state,p.index,p.fitness);
        return evolve_state.total_evaluations == before + 1 ? 0 : -1;
    }
    if (p.op == EVOLVE_CMD_SELECT) {
        if (evolve_state.population_size == 0) return -1;
        evolve_select(&evolve_state); return 0;
    }
    if (p.op == EVOLVE_CMD_QUERY_BEST) return evolve_get_best(&evolve_state) ? 0 : -1;
    return -1;
}
int evolve_handle_message(const Message* msg) {
    if (msg && msg->type == MSG_REQUEST) return evolve_handle_command(msg);
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(EvolveReportMsg)) {
        return -1;
    }
    EvolveReportMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    if (payload.population_size < 0 ||
        payload.population_size > POPULATION_SIZE ||
        !evolve_unit_or_unreported(payload.mutation_rate) ||
        !evolve_unit_or_unreported(payload.crossover_rate) ||
        payload.generation < 0 || payload.total_evaluations < 0 ||
        !evolve_unit_or_unreported(payload.avg_fitness) ||
        !evolve_unit_or_unreported(payload.best_fitness_ever) ||
        (payload.avg_fitness >= 0.0f &&
         payload.best_fitness_ever >= 0.0f &&
         payload.avg_fitness > payload.best_fitness_ever) ||
        payload.stagnant_generations < 0 ||
        payload.self_evolve_enabled != 0 ||
        payload.evolve_interval < 0) {
        return -1;
    }
    /* Population contents are unreported; never keep stale
     * individuals under new totals. */
    memset(evolve_state.population, 0,
           sizeof(evolve_state.population));
    memset(&evolve_state.best_individual, 0,
           sizeof(evolve_state.best_individual));
    evolve_state.population_size = payload.population_size;
    evolve_state.mutation_rate = payload.mutation_rate;
    evolve_state.crossover_rate = payload.crossover_rate;
    evolve_state.generation = payload.generation;
    evolve_state.total_evaluations = (long)payload.total_evaluations;
    evolve_state.avg_fitness = payload.avg_fitness;
    evolve_state.best_fitness_ever = payload.best_fitness_ever;
    evolve_state.stagnant_generations = payload.stagnant_generations;
    evolve_state.self_evolve_enabled = false;
    evolve_state.evolve_interval = payload.evolve_interval;
    return 0;
}

EvolveState* evolve_module_state(void) {
    return &evolve_state;
}

Module* evolve_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "evolve", &evolve_state, evolve_init,
                      evolve_run, evolve_cleanup);
    }
    return &m;
}
