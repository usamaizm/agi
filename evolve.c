#include "evolve.h"
#include "cognition.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <time.h>
#include <math.h>

static EvolveState evolve_state = {0};

void evolve_init(void* state) {
    EvolveState* e = (EvolveState*)state;
    e->population_size = POPULATION_SIZE;
    e->mutation_rate = 0.4f;  
    e->crossover_rate = 0.7f;
    e->generation = 0;
    e->total_evaluations = 0;
    e->avg_fitness = 0.0f;
    e->best_fitness_ever = 0.0f;
    e->stagnant_generations = 0;
    e->self_evolve_enabled = false;  
    e->evolve_interval = 10;
    e->last_evolution = time(NULL);
    e->best_individual.fitness = 0.0f;

    for (int i = 0; i < e->population_size; i++) {
        e->population[i].fitness = 0.0f;
        e->population[i].age = 0;
        e->population[i].birth_time = time(NULL);
        e->population[i].curiosity = 0.5f + ((float)rand() / RAND_MAX) * 0.3f;
        e->population[i].learning_rate = 0.05f + ((float)rand() / RAND_MAX) * 0.1f;
        e->population[i].memory_decay = 0.9f + ((float)rand() / RAND_MAX) * 0.08f;
        e->population[i].reasoning_depth = 1.0f + ((float)rand() / RAND_MAX) * 2.0f;
        for (int j = 0; j < GENE_COUNT; j++) {
            e->population[i].genes[j] = (float)rand() / RAND_MAX;
        }
    }

    printf("[Evolve] Module initialized, population: %d\n", e->population_size);
    printf("[Evolve] Self-evolution: %s\n", e->self_evolve_enabled ? "ENABLED" : "disabled");
}

Individual* evolve_get_best(EvolveState* e) {
    if (!e) return NULL;

    Individual* best = &e->population[0];
    for (int i = 1; i < e->population_size; i++) {
        if (e->population[i].fitness > best->fitness) {
            best = &e->population[i];
        }
    }
    return best;
}

Individual* evolve_get_current(EvolveState* e) {
    if (!e || e->generation == 0) return NULL;
    return &e->population[e->generation % e->population_size];
}

void evolve_evaluate(EvolveState* e, int individual_index, float fitness) {
    if (!e || individual_index < 0 || individual_index >= e->population_size) return;

    if (!isfinite(fitness)) return;
    if (fitness < 0.0f) fitness = 0.0f;
    if (fitness > 1.0f) fitness = 1.0f;
    e->population[individual_index].fitness = fitness;
    e->total_evaluations++;

    if (fitness > e->best_fitness_ever) {
        e->best_fitness_ever = fitness;
        e->best_individual = e->population[individual_index];
    }
    
    
    if (e->generation > 5) {
        float similarity = 0.0f;
        int comparisons = 0;
        for (int i = 0; i < e->population_size; i++) {
            for (int j = i + 1; j < e->population_size; j++) {
                float dist = 0.0f;
                for (int k = 0; k < GENE_COUNT; k++) {
                    float diff = e->population[i].genes[k] - e->population[j].genes[k];
                    dist += diff * diff;
                }
                similarity += 1.0f / (1.0f + dist); 
                comparisons++;
            }
        }
        if (comparisons > 0) {
            similarity /= comparisons;
            
            if (similarity > 0.8f) {
                e->mutation_rate = fminf(0.5f, e->mutation_rate * 1.1f);
            }
        }
    }
}

void evolve_select(EvolveState* e) {
    if (!e) return;

    for (int i = 0; i < e->population_size - 1; i++) {
        for (int j = i + 1; j < e->population_size; j++) {
            if (e->population[i].fitness < e->population[j].fitness) {
                Individual temp = e->population[i];
                e->population[i] = e->population[j];
                e->population[j] = temp;
            }
        }
    }
}

void evolve_crossover(EvolveState* e) {
    if (!e) return;

    for (int i = 2; i < e->population_size; i += 2) {
        if ((float)rand() / RAND_MAX < e->crossover_rate) {
            int crossover_point = rand() % GENE_COUNT;
            for (int j = 0; j < crossover_point; j++) {
                float temp = e->population[i].genes[j];
                e->population[i].genes[j] = e->population[i - 1].genes[j];
                e->population[i - 1].genes[j] = temp;
            }
            float temp_cur = e->population[i].curiosity;
            e->population[i].curiosity = e->population[i - 1].curiosity;
            e->population[i - 1].curiosity = temp_cur;
            float temp_lr = e->population[i].learning_rate;
            e->population[i].learning_rate = e->population[i - 1].learning_rate;
            e->population[i - 1].learning_rate = temp_lr;
        }
    }
}

void evolve_mutate(EvolveState* e) {
    if (!e) return;

    
    float adaptive_mutation_rate = e->mutation_rate;
    if (e->stagnant_generations > 5) {
        adaptive_mutation_rate = fminf(0.5f, e->mutation_rate * (1.0f + (e->stagnant_generations * 0.1f)));
    }

    for (int i = 2; i < e->population_size; i++) {
        
        for (int j = 0; j < GENE_COUNT; j++) {
            if ((float)rand() / RAND_MAX < adaptive_mutation_rate) {
                
                float mutation_strength = 0.1f + (e->stagnant_generations * 0.02f);
                if (mutation_strength > 0.3f) mutation_strength = 0.3f;
                
                float gaussian = 0.0f;
                for (int k = 0; k < 3; k++) { 
                    gaussian += (float)rand() / RAND_MAX;
                }
                gaussian = (gaussian - 1.5f) * mutation_strength;
                
                e->population[i].genes[j] += gaussian;
                if (e->population[i].genes[j] < 0.0f) e->population[i].genes[j] = 0.0f;
                if (e->population[i].genes[j] > 1.0f) e->population[i].genes[j] = 1.0f;
            }
        }
        
        
        if ((float)rand() / RAND_MAX < adaptive_mutation_rate) {
            float mutation_strength = 0.05f + (e->stagnant_generations * 0.01f);
            if (mutation_strength > 0.15f) mutation_strength = 0.15f;
            
            float gaussian = 0.0f;
            for (int k = 0; k < 3; k++) {
                gaussian += (float)rand() / RAND_MAX;
            }
            gaussian = (gaussian - 1.5f) * mutation_strength;
            
            e->population[i].curiosity += gaussian;
            if (e->population[i].curiosity < 0.1f) e->population[i].curiosity = 0.1f;
            if (e->population[i].curiosity > 1.0f) e->population[i].curiosity = 1.0f;
        }
        
        if ((float)rand() / RAND_MAX < adaptive_mutation_rate) {
            float mutation_strength = 0.01f + (e->stagnant_generations * 0.005f);
            if (mutation_strength > 0.05f) mutation_strength = 0.05f;
            
            float gaussian = 0.0f;
            for (int k = 0; k < 3; k++) {
                gaussian += (float)rand() / RAND_MAX;
            }
            gaussian = (gaussian - 1.5f) * mutation_strength;
            
            e->population[i].learning_rate += gaussian;
            if (e->population[i].learning_rate < 0.01f) e->population[i].learning_rate = 0.01f;
            if (e->population[i].learning_rate > 0.5f) e->population[i].learning_rate = 0.5f;
        }
        
        if ((float)rand() / RAND_MAX < adaptive_mutation_rate) {
            float mutation_strength = 0.025f + (e->stagnant_generations * 0.005f);
            if (mutation_strength > 0.1f) mutation_strength = 0.1f;
            
            float gaussian = 0.0f;
            for (int k = 0; k < 3; k++) {
                gaussian += (float)rand() / RAND_MAX;
            }
            gaussian = (gaussian - 1.5f) * mutation_strength;
            
            e->population[i].memory_decay += gaussian;
            if (e->population[i].memory_decay < 0.5f) e->population[i].memory_decay = 0.5f;
            if (e->population[i].memory_decay > 0.99f) e->population[i].memory_decay = 0.99f;
        }
        
        if ((float)rand() / RAND_MAX < adaptive_mutation_rate) {
            float mutation_strength = 0.02f + (e->stagnant_generations * 0.005f);
            if (mutation_strength > 0.1f) mutation_strength = 0.1f;
            
            float gaussian = 0.0f;
            for (int k = 0; k < 3; k++) {
                gaussian += (float)rand() / RAND_MAX;
            }
            gaussian = (gaussian - 1.5f) * mutation_strength;
            
            e->population[i].reasoning_depth += gaussian;
            if (e->population[i].reasoning_depth < 0.5f) e->population[i].reasoning_depth = 0.5f;
            if (e->population[i].reasoning_depth > 3.0f) e->population[i].reasoning_depth = 3.0f;
        }
    }
    
    
    if (e->generation > 0 && e->generation % 20 == 0 && e->stagnant_generations > 10) {
        
        evolve_select(e); 
        int replace_start = e->population_size / 2; 
        for (int i = replace_start; i < e->population_size; i++) {
            e->population[i].fitness = 0.0f;
            e->population[i].age = 0;
            e->population[i].birth_time = time(NULL);
            e->population[i].curiosity = 0.5f + ((float)rand() / RAND_MAX) * 0.3f;
            e->population[i].learning_rate = 0.05f + ((float)rand() / RAND_MAX) * 0.1f;
            e->population[i].memory_decay = 0.9f + ((float)rand() / RAND_MAX) * 0.08f;
            e->population[i].reasoning_depth = 1.0f + ((float)rand() / RAND_MAX) * 2.0f;
            for (int j = 0; j < GENE_COUNT; j++) {
                e->population[i].genes[j] = (float)rand() / RAND_MAX;
            }
        }
        e->stagnant_generations = 0; 
        printf("[Evolve] Injected random diversity due to stagnation\n");
    }
}

void evolve_next_generation(EvolveState* e) {
    if (!e) return;

    evolve_select(e);

    float sum_fitness = 0.0f;
    for (int i = 0; i < e->population_size; i++) {
        sum_fitness += e->population[i].fitness;
    }
    e->avg_fitness = sum_fitness / e->population_size;

    Individual* best = evolve_get_best(e);
    if (best && best->fitness <= e->best_individual.fitness) {
        e->stagnant_generations++;
    } else {
        e->stagnant_generations = 0;
    }

    e->population[0] = e->best_individual;
    e->population[1] = e->best_individual;

    evolve_crossover(e);
    evolve_mutate(e);

    for (int i = 2; i < e->population_size; i++) {
        e->population[i].age = 0;
        e->population[i].birth_time = time(NULL);
    }

    e->generation++;

    if (e->stagnant_generations > 10) {
        e->mutation_rate *= 1.5f;
        if (e->mutation_rate > 0.5f) e->mutation_rate = 0.5f;
        e->stagnant_generations = 0;
    }
}

void evolve_collect_fitness(EvolveState* e, void* cog) {
    (void)e;
    (void)cog;
    /* Capability scores must come from an external, reproducible benchmark.
     * Counts, self-reported appreciation, and unscored predictions are not
     * valid fitness signals. Use evolve_evaluate() with benchmark results. */
}

void evolve_apply_genes(EvolveState* e, void* cog) {
    (void)e;
    (void)cog;
    /* Automatic mutation of live cognition is intentionally disabled until
     * candidate changes can be isolated, tested, and rolled back. */
}

void evolve_enable_self_evolution(EvolveState* e, bool enable) {
    if (!e) return;
    e->self_evolve_enabled = false;
    printf("[Evolve] Automatic self-modification remains disabled; "
           "external benchmark and rollback gates are required.\n");
    (void)enable;
}

void evolve_run(void* state) {
    EvolveState* e = (EvolveState*)state;
    if (!e) return;

    if (e->self_evolve_enabled) {
        evolve_next_generation(e);
        e->last_evolution = time(NULL);
        printf("[Evolve] Generation %d: avg_fitness=%.2f%% best=%.2f%%\n",
               e->generation, e->avg_fitness * 100, e->best_fitness_ever * 100);
    }
}

void evolve_cleanup(void* state) {
    EvolveState* e = (EvolveState*)state;
    if (e) {
        printf("[Evolve] Generations: %d\n", e->generation);
        printf("[Evolve] Total evaluations: %ld\n", e->total_evaluations);
        printf("[Evolve] Best fitness ever: %.4f\n", e->best_fitness_ever);
        printf("[Evolve] Final avg fitness: %.4f\n", e->avg_fitness);
    }
}

EvolveState* evolve_module_state(void) {
    return &evolve_state;
}

Module* evolve_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "evolve", &evolve_state, evolve_init, evolve_run, evolve_cleanup);
    }
    return &m;
}
