#ifndef STATE_MANAGER_H
#define STATE_MANAGER_H

#include "cognition.h"
#include "counter_factual.h"
#include "episodic_memory.h"
#include "knowledge.h"
#include "memory.h"
#include "working_memory.h"

#include <stdint.h>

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
    STATE_STORE_LTM             = 1u << 6,
    STATE_STORE_COGNITION       = 1u << 7,
    STATE_STORE_KNOWLEDGE_GRAPH = 1u << 8,
    /* Milestone D (D2): the learning store (learning.dat v1:
     * LearningState + curiosity UCB state + metacognition
     * counters). The learning state is reached through its module
     * singleton, not through AGIState, so no struct change here. */
    STATE_STORE_LEARNING        = 1u << 9
};

typedef struct {
    uint32_t loaded_mask;
    uint32_t missing_mask;
    uint32_t failed_mask;
    uint32_t saved_mask;
    /* Stores that loaded with warnings (same bit positions as the
     * other masks): a store is in warning_mask when it loaded but a
     * loader reported skipped or degraded records — e.g. the
     * semantic web with skipped_lines > 0. Loaded-with-warnings is
     * distinguishable from loaded-clean and from failed. */
    uint32_t warning_mask;
} StatePersistenceReport;

int state_manager_bind(AGIState *state);
int state_manager_load(AGIState *state, StatePersistenceReport *report);
int state_manager_reload(AGIState *state, StatePersistenceReport *report);
int state_manager_save(AGIState *state, StatePersistenceReport *report);

#endif
