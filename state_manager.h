#ifndef STATE_MANAGER_H
#define STATE_MANAGER_H

#include "cognition.h"
#include "counter_factual.h"
#include "episodic_memory.h"
#include "knowledge.h"
#include "memory.h"
#include "working_memory.h"

#include <stdint.h>

/*
 * Canonical application-state root.
 *
 * Module implementations remain responsible for their storage layout, but
 * the application lifecycle obtains every authoritative store through this
 * one binding. These are borrowed pointers to the module-owned singletons;
 * this structure never creates shadow copies.
 */
typedef struct {
    Cognition *cognition;
    KnowledgeState *knowledge;
    MemoryState *memory;
    WorkingMemory *working_memory;
    EpisodicMemoryState *episodic_memory;
    CounterFactualState *counter_factual;
} AGIState;

enum {
    STATE_STORE_KNOWLEDGE       = 1u << 0,
    STATE_STORE_MEMORY          = 1u << 1,
    STATE_STORE_WORKING_MEMORY  = 1u << 2,
    STATE_STORE_EPISODIC        = 1u << 3,
    STATE_STORE_COUNTERFACTUAL  = 1u << 4,
    STATE_STORE_SEMANTIC_WEB    = 1u << 5,
    STATE_STORE_LTM             = 1u << 6
};

typedef struct {
    uint32_t loaded_mask;
    uint32_t missing_mask;
    uint32_t failed_mask;
    uint32_t saved_mask;
} StatePersistenceReport;

/* Bind the canonical module-owned state instances. */
int state_manager_bind(AGIState *state);

/* Load existing snapshots. Missing files are normal on first startup. */
int state_manager_load(AGIState *state, StatePersistenceReport *report);

/* Reload user-editable knowledge on an explicit interactive load. */
int state_manager_reload(AGIState *state, StatePersistenceReport *report);

/* Save all stores that currently expose a supported persistence API. */
int state_manager_save(AGIState *state, StatePersistenceReport *report);

#endif
