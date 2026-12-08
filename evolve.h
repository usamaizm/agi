#ifndef EVOLVE_H
#define EVOLVE_H

#include "module.h"
#include <time.h>
#include <stdbool.h>

#define MAX_GENERATIONS 64
#define MAX_MUTATIONS 16
#define POPULATION_SIZE 8
#define GENE_COUNT 16

typedef struct {
    float fitness;
    float genes[GENE_COUNT];
    int age;
    time_t birth_time;
    float curiosity;
    float learning_rate;
    float memory_decay;
    float reasoning_depth;
} Individual;

typedef struct {
    Individual population[POPULATION_SIZE];
    int population_size;
    Individual best_individual;
    float mutation_rate;
    float crossover_rate;
    int generation;
    long total_evaluations;
    float avg_fitness;
    float best_fitness_ever;
    int stagnant_generations;
    bool self_evolve_enabled;
    int evolve_interval;
    time_t last_evolution;
} EvolveState;

void evolve_init(void* state);
void evolve_run(void* state);
void evolve_cleanup(void* state);

Individual* evolve_get_best(EvolveState* evolve_state);
Individual* evolve_get_current(EvolveState* evolve_state);
void evolve_evaluate(EvolveState* evolve_state, int individual_index, float fitness);
void evolve_select(EvolveState* evolve_state);
void evolve_crossover(EvolveState* evolve_state);
void evolve_mutate(EvolveState* evolve_state);
void evolve_next_generation(EvolveState* evolve_state);
void evolve_apply_genes(EvolveState* evolve_state, void* cog);
void evolve_collect_fitness(EvolveState* evolve_state, void* cog);
void evolve_enable_self_evolution(EvolveState* evolve_state, bool enable);

EvolveState* evolve_module_state(void);
Module* evolve_module(void);

#endif