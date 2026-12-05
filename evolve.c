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
    e->self_evolve_enabled = true;  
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
    if (!e || !cog) return;
    Cognition* c = (Cognition*)cog;

    float fitness = 0.0f;
    
    fitness += (float)c->relation_count / 64.0f * 0.25f;
    
    fitness += (float)c->hypo_count / 32.0f * 0.2f;
    
    fitness += (float)c->concept_count / 64.0f * 0.15f;
    
    fitness += c->prediction_accuracy * 0.15f;
    
    fitness += c->appreciation * 0.1f;
    
    fitness += fminf(1.0f, (float)c->cycles / 10000.0f) * 0.1f;
    
    float goal_progress = 0.0f;
    for (int i = 0; i < c->goal_count; i++) {
        goal_progress += c->goals[i].priority;
    }
    if (c->goal_count > 0) {
        goal_progress /= c->goal_count;
    }
    fitness += goal_progress * 0.05f;

    int idx = e->generation % e->population_size;
    evolve_evaluate(e, idx, fitness);
}

void evolve_apply_genes(EvolveState* e, void* cog) {
    if (!e || !cog) return;
    if (e->generation < 2) return;

    Individual* best = evolve_get_best(e);
    if (!best) return;

    Cognition* c = (Cognition*)cog;

    c->curiosity_level = best->curiosity;
    c->learning_rate = best->learning_rate;

    if (best->genes[0] > 0.5f) c->prediction_accuracy += 0.05f;
    if (best->genes[1] > 0.5f && c->hypo_count < MAX_HYPOS) c->hypo_count++;
    if (best->genes[2] > 0.7f) c->curiosity_level = best->genes[2];

    if (c->prediction_accuracy > 0.9f) c->prediction_accuracy = 0.9f;

    printf("[Evolve] Applied genes: curiosity=%.1f%% learning=%.1f%% accuracy=%.0f%%\n",
           best->curiosity * 100, best->learning_rate * 100, c->prediction_accuracy * 100);
}

void evolve_enable_self_evolution(EvolveState* e, bool enable) {
    if (!e) return;
    e->self_evolve_enabled = enable;
    printf("[Evolve] Self-evolution %s\n", enable ? "ENABLED" : "disabled");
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
