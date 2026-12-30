#ifndef EVOLVE_H
#define EVOLVE_H

#include "module.h"
#include "port.h"
#include <stdint.h>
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
    float mutation_rate;  /* -1 = unreported */
    float crossover_rate; /* -1 = unreported */
    int generation;
    long total_evaluations;
    float avg_fitness;       /* -1 = unreported */
    float best_fitness_ever; /* -1 = unreported */
    int stagnant_generations;
    bool self_evolve_enabled;
    int evolve_interval;
    time_t last_evolution;
} EvolveState;

void evolve_init(void* state);
void evolve_run(void* state);
void evolve_cleanup(void* state);

/* Best recorded individual, or NULL when none is recorded. */
Individual* evolve_get_best(EvolveState* evolve_state);
Individual* evolve_get_current(EvolveState* evolve_state);
/* Records a benchmark fitness exactly; a value outside
 * finite 0..1 records nothing instead of clamping. */
void evolve_evaluate(EvolveState* evolve_state, int individual_index, float fitness);
void evolve_select(EvolveState* evolve_state);
void evolve_crossover(EvolveState* evolve_state);
void evolve_mutate(EvolveState* evolve_state);
void evolve_next_generation(EvolveState* evolve_state);
void evolve_apply_genes(EvolveState* evolve_state, void* cog);
void evolve_collect_fitness(EvolveState* evolve_state, void* cog);
/* Automatic self-modification remains disabled; enabling
 * records nothing until external benchmark and rollback
 * gates exist. */
void evolve_enable_self_evolution(EvolveState* evolve_state, bool enable);

/* Binary MSG_NOTIFY payload: producer-reported totals,
 * recorded exactly; population contents are unreported
 * (zeroed) and never fabricated or used, and nothing
 * evolves by message. Rates and fitness are -1
 * (unreported) or finite 0..1; a report claiming
 * self-evolution enabled rejects. */
typedef struct {
    int32_t population_size;      /* 0..POPULATION_SIZE */
    float mutation_rate;          /* -1 or finite 0..1 */
    float crossover_rate;         /* -1 or finite 0..1 */
    int32_t generation;           /* >= 0 */
    int64_t total_evaluations;    /* >= 0 */
    float avg_fitness;            /* -1 or finite 0..1 */
    float best_fitness_ever;      /* -1 or finite 0..1 */
    int32_t stagnant_generations; /* >= 0 */
    int32_t self_evolve_enabled;  /* exactly 0 */
    int32_t evolve_interval;      /* >= 0 */
} EvolveReportMsg;

/* Real handler (dummy-handler tranche 38): MSG_NOTIFY
 * EvolveReportMsg records the producer-reported totals
 * exactly. Unknown types and malformed payloads reject
 * (-1) with state untouched. */

#define EVOLVE_CMD_MAGIC 0x45563131u
typedef enum { EVOLVE_CMD_EVALUATE=1, EVOLVE_CMD_SELECT=2, EVOLVE_CMD_QUERY_BEST=3 } EvolveCmdOp;
typedef struct { uint32_t magic; int32_t op; int32_t index; float fitness; } EvolveCmdMsg;
/* Tranche 7: MSG_REQUEST evaluate/select/query-best. No generation/self-evolution by message. */
int evolve_handle_message(const Message* msg);

EvolveState* evolve_module_state(void);
Module* evolve_module(void);

#endif
