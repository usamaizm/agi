#include "state_manager.h"
#include "cognition_persistence.h"
#include "persistence.h"
#include "semantic_web.h"
#include "long_term_memory.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static Cognition cognition;
static KnowledgeState knowledge;
static MemoryState memory;
static WorkingMemory working;
static EpisodicMemoryState episodic;
static CounterFactualState counterfactual;
static int load_knowledge_result;
static int load_memory_result;
static int save_episodic_result;
static int save_semantic_result;
static int ltm_init_result;
static int ltm_save_result;
static int ltm_init_calls;
static int cognition_load_calls;
static int cognition_save_calls;
static int load_calls[5];
static int save_calls[8];
static int graph_load_status;
static int graph_reload_calls;
static int graph_save_result;

Cognition *cognition_module_state(void) { return &cognition; }
int cognition_load(Cognition *state, const char *path) { (void)state; (void)path; ++cognition_load_calls; return 0; }
int cognition_save(const Cognition *state, const char *path) { (void)state; (void)path; ++cognition_save_calls; return 0; }
KnowledgeState *knowledge_module_state(void) { return &knowledge; }
MemoryState *memory_module_state(void) { return &memory; }
WorkingMemory *working_memory_module_state(void) { return &working; }
EpisodicMemoryState *episodic_memory_module_state(void) { return &episodic; }
CounterFactualState *counter_factual_module_state(void) { return &counterfactual; }
int knowledge_graph_load_status(void) { return graph_load_status; }
int knowledge_graph_reload(void) { ++graph_reload_calls; graph_load_status = 1; return 0; }
int kg_save(const char *path) { (void)path; ++save_calls[7]; return graph_save_result; }

int knowledge_load(KnowledgeState *state) {
    (void)state; ++load_calls[0]; return load_knowledge_result;
}
int memory_load(MemoryState *state, const char *path) {
    (void)state; (void)path; ++load_calls[1]; return load_memory_result;
}
int wm_load(WorkingMemory *state, const char *path) {
    (void)state; (void)path; ++load_calls[2]; return 0;
}
int episodic_load(EpisodicMemoryState *state, const char *path) {
    (void)state; (void)path; ++load_calls[3]; return 0;
}
int counter_factual_load(CounterFactualState *state, const char *path) {
    (void)state; (void)path; ++load_calls[4]; return 0;
}
int knowledge_save(KnowledgeState *state) {
    (void)state; ++save_calls[0]; return 0;
}
int memory_save(const MemoryState *state, const char *path) {
    (void)state; (void)path; ++save_calls[1]; return 0;
}
int wm_save(const WorkingMemory *state, const char *path) {
    (void)state; (void)path; ++save_calls[2]; return 0;
}
int episodic_save(const EpisodicMemoryState *state, const char *path) {
    (void)state; (void)path; ++save_calls[3]; return save_episodic_result;
}
int counter_factual_save(const CounterFactualState *state, const char *path) {
    (void)state; (void)path; ++save_calls[4]; return 0;
}
agi_status ltm_init(void) {
    ++ltm_init_calls;
    return (agi_status)ltm_init_result;
}
agi_status ltm_save(void) {
    ++save_calls[6];
    return (agi_status)ltm_save_result;
}

agi_status semantic_web_save(void) {
    ++save_calls[5];
    return (agi_status)save_semantic_result;
}

static void touch(const char *path) {
    FILE *file = fopen(path, "wb");
    assert(file != NULL);
    assert(fputs("present", file) >= 0);
    assert(fclose(file) == 0);
}

static void remove_snapshots(void) {
    remove("cognition.dat");
    remove("cognition.dat.tmp");
    remove("ltm.dat");
    remove("knowledge.dat");
    remove("semantic_web.dat");
    remove("memory.dat");
    remove("wm.dat");
    remove("episodes.dat");
    remove("counterfactuals.dat");
    remove("knowledge_graph.dat");
}

int main(void) {
    AGIState state = {0};
    StatePersistenceReport report;
    remove_snapshots();

    assert(state_manager_bind(&state) == 0);
    assert(state.cognition == &cognition);
    assert(state.knowledge == &knowledge);
    assert(state.memory == &memory);
    assert(state.working_memory == &working);
    assert(state.episodic_memory == &episodic);
    assert(state.counter_factual == &counterfactual);

    /* Missing snapshots are expected on first startup, not load failures. */
    assert(state_manager_load(&state, &report) == 0);
    assert(report.failed_mask == 0);
    assert(report.loaded_mask == 0);
    assert((report.missing_mask &
            (STATE_STORE_KNOWLEDGE | STATE_STORE_SEMANTIC_WEB | STATE_STORE_LTM)) ==
           (STATE_STORE_KNOWLEDGE | STATE_STORE_SEMANTIC_WEB | STATE_STORE_LTM));
    assert((report.missing_mask & STATE_STORE_KNOWLEDGE_GRAPH) != 0);
    assert((report.missing_mask &
            (STATE_STORE_MEMORY | STATE_STORE_WORKING_MEMORY |
             STATE_STORE_EPISODIC | STATE_STORE_COUNTERFACTUAL)) ==
           (STATE_STORE_MEMORY | STATE_STORE_WORKING_MEMORY |
            STATE_STORE_EPISODIC | STATE_STORE_COUNTERFACTUAL));

    touch("cognition.dat");
    touch("knowledge.dat");
    touch("semantic_web.dat"); /* saved after startup; no reload API */
    touch("memory.dat");
    touch("wm.dat");
    touch("episodes.dat");
    touch("counterfactuals.dat");
    touch("knowledge_graph.dat");
    load_memory_result = 0;
    assert(state_manager_reload(&state, &report) == 0);
    assert(report.failed_mask == 0);
    assert((report.loaded_mask &
            (STATE_STORE_COGNITION | STATE_STORE_KNOWLEDGE |
             STATE_STORE_MEMORY | STATE_STORE_WORKING_MEMORY | STATE_STORE_EPISODIC |
             STATE_STORE_COUNTERFACTUAL | STATE_STORE_KNOWLEDGE_GRAPH)) ==
           (STATE_STORE_COGNITION | STATE_STORE_KNOWLEDGE |
            STATE_STORE_MEMORY | STATE_STORE_WORKING_MEMORY | STATE_STORE_EPISODIC |
            STATE_STORE_COUNTERFACTUAL | STATE_STORE_KNOWLEDGE_GRAPH));
    assert((report.missing_mask & (STATE_STORE_SEMANTIC_WEB | STATE_STORE_LTM)) ==
           (STATE_STORE_SEMANTIC_WEB | STATE_STORE_LTM));
    assert(ltm_init_calls == 1);
    assert(graph_reload_calls == 1);
    assert(cognition_load_calls == 1 && load_calls[0] == 1 && load_calls[1] == 1 &&
           load_calls[2] == 1 && load_calls[3] == 1 && load_calls[4] == 1);

    load_knowledge_result = -1;
    assert(state_manager_reload(&state, &report) == -1);
    assert(report.failed_mask == STATE_STORE_KNOWLEDGE);
    assert((report.loaded_mask & STATE_STORE_KNOWLEDGE) == 0);
    load_knowledge_result = 0;

    load_memory_result = -1;
    assert(state_manager_reload(&state, &report) == -1);
    assert(report.failed_mask == STATE_STORE_MEMORY);

    save_episodic_result = -1;
    assert(state_manager_save(&state, &report) == -1);
    assert(report.failed_mask == STATE_STORE_EPISODIC);
    assert((report.saved_mask &
            (STATE_STORE_COGNITION | STATE_STORE_KNOWLEDGE | STATE_STORE_MEMORY |
             STATE_STORE_WORKING_MEMORY | STATE_STORE_COUNTERFACTUAL |
             STATE_STORE_SEMANTIC_WEB | STATE_STORE_LTM | STATE_STORE_KNOWLEDGE_GRAPH)) ==
           (STATE_STORE_COGNITION | STATE_STORE_KNOWLEDGE | STATE_STORE_MEMORY |
            STATE_STORE_WORKING_MEMORY | STATE_STORE_COUNTERFACTUAL |
            STATE_STORE_SEMANTIC_WEB | STATE_STORE_LTM | STATE_STORE_KNOWLEDGE_GRAPH));
    for (int i = 0; i < 8; ++i) assert(save_calls[i] == 1);
    assert(cognition_save_calls == 1);

    remove_snapshots();
    return 0;
}
