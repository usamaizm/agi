#include "reproduction.h"
#include "knowledge.h"
#include "ai.h"
#include "brain.h"
#include "spawn.h"
#include <stdio.h>
#include <time.h>

static ReproductionState reproduction_state = {0};

void reproduction_init(void* state) {
    ReproductionState* r = (ReproductionState*)state;
    r->is_parent = 0;
    r->offspring_count = 0;
    r->fitness = 0.0f;
    r->last_reproduction = time(NULL);
    r->reproduction_enabled = 1;
}

int reproduction_attempt(ReproductionState* r) {
    if (!r || !r->reproduction_enabled) return 0;
    if (r->offspring_count >= MAX_OFFSPRING) return 0;
    if (r->fitness < 0.6f) return 0;

    r->offspring_count++;
    r->is_parent = 1;
    r->last_reproduction = time(NULL);

    printf("[Reproduction] Offspring created! Total: %d\n", r->offspring_count);
    return 1;
}

int reproduction_get_offspring_count(ReproductionState* r) {
    return r ? r->offspring_count : 0;
}

void reproduction_run(void* state) {
    (void)state;
}

void reproduction_cleanup(void* state) {
    ReproductionState* r = (ReproductionState*)state;
    if (r) {
        printf("[Reproduction] Offspring: %d, Fitness: %.2f\n", 
               r->offspring_count, r->fitness);
    }
}

ReproductionState* reproduction_module_state(void) {
    return &reproduction_state;
}

Module* reproduction_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "reproduction", &reproduction_state, 
                     reproduction_init, reproduction_run, reproduction_cleanup);
    }
    return &m;
}