#include "state_manager.h"
#include "cognition_persistence.h"
#include "persistence.h"
#include "semantic_web.h"
#include "long_term_memory.h"
/* Milestone D (D2): the learning store stubs. */
#include "learning.h"
#include "learning_persistence.h"
#include "curiosity.h"
#include "metacognition.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static Cognition cognition;
static KnowledgeState knowledge;
static MemoryState memory;
static WorkingMemory working;
static EpisodicMemoryState episodic;
static CounterFactualState counterfactual;
/* Milestone D (D2): the learning store's module states, reached
 * through their singletons like the other stores. */
static LearningState learning_state;
static curiosity_state curiosity;
static MetacognitionState metacognition;
static int load_knowledge_result;
static agi_status load_memory_result;
static int load_learning_result;
static int save_episodic_result;
static int save_semantic_result;
static int save_learning_result;
static int ltm_init_result;
static int ltm_save_result;
static int ltm_init_calls;
static int ltm_reload_result;
static int ltm_reload_calls;
static int merge_calls;
static int web_skipped_lines;
static int cognition_load_calls;
static int cognition_save_calls;
static int load_calls[6];
static int save_calls[9];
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

/* Stage D: reload merges instead of replacing (knowledge_load is no
 * longer called by the state manager). The stub returns the merged
 * count on success (>= 0) or -1, matching the real contract. */
int knowledge_load_merge(KnowledgeState *state) {
    (void)state; ++merge_calls; return load_knowledge_result;
}
agi_status memory_load(MemoryState *state, const char *path) {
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
/* Milestone D (D2): the learning store. learning_load is the
 * files[] entry after counterfactuals (index 5); learning_save is
 * the results[] entry after the knowledge graph (index 8). */
LearningState *learning_module_state(void) { return &learning_state; }
curiosity_state *curiosity_get(void) { return &curiosity; }
MetacognitionState *metacognition_module_state(void) { return &metacognition; }
int learning_load(LearningState *l, curiosity_state *cs, MetacognitionState *m, const char *path) {
    (void)l; (void)cs; (void)m; (void)path; ++load_calls[5]; return load_learning_result;
}
int learning_save(const LearningState *l, const curiosity_state *cs, const MetacognitionState *m, const char *path) {
    (void)l; (void)cs; (void)m; (void)path; ++save_calls[8]; return save_learning_result;
}
int knowledge_save(KnowledgeState *state) {
    (void)state; ++save_calls[0]; return 0;
}
agi_status memory_save(const MemoryState *state, const char *path) {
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
agi_status ltm_reload(void) {
    ++ltm_reload_calls;
    return (agi_status)ltm_reload_result;
}
agi_status ltm_save(void) {
    ++save_calls[6];
    return (agi_status)ltm_save_result;
}

agi_status semantic_web_save(void) {
    ++save_calls[5];
    return (agi_status)save_semantic_result;
}

/* Stage D: the state manager records a warning when the web loader
 * skipped lines. The stub reports the configured skip count. */
semantic_web_load_report semantic_web_load_status(void) {
    semantic_web_load_report report = {0};
    report.skipped_lines = web_skipped_lines;
    return report;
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
    remove("learning.dat");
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
    knowledge.load_status = -1; /* ignored while knowledge.dat is absent */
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
    /* Milestone D (D2): a missing learning.dat is likewise
     * expected on first startup, not a failure. */
    assert((report.missing_mask & STATE_STORE_LEARNING) != 0);

    touch("cognition.dat");
    touch("knowledge.dat");
    /* A present but malformed file must not be reported as a clean load. */
    assert(state_manager_load(&state, &report) == -1);
    assert((report.failed_mask & STATE_STORE_KNOWLEDGE) != 0);
    knowledge.load_status = 0;
    /* The malformed-load probe above also loaded the present
     * cognition.dat exactly once; reset its counter so the reload
     * assertions below count only the reload. */
    assert(cognition_load_calls == 1);
    cognition_load_calls = 0;
    touch("semantic_web.dat"); /* saved after startup; presence is reported at load */
    touch("memory.dat");
    touch("wm.dat");
    touch("episodes.dat");
    touch("counterfactuals.dat");
    touch("knowledge_graph.dat");
    touch("learning.dat");
    load_memory_result = AGI_OK;
    assert(state_manager_reload(&state, &report) == 0);
    assert(report.failed_mask == 0);
    assert((report.loaded_mask &
            (STATE_STORE_COGNITION | STATE_STORE_KNOWLEDGE |
             STATE_STORE_MEMORY | STATE_STORE_WORKING_MEMORY | STATE_STORE_EPISODIC |
             STATE_STORE_COUNTERFACTUAL | STATE_STORE_KNOWLEDGE_GRAPH |
             STATE_STORE_LEARNING)) ==
           (STATE_STORE_COGNITION | STATE_STORE_KNOWLEDGE |
            STATE_STORE_MEMORY | STATE_STORE_WORKING_MEMORY | STATE_STORE_EPISODIC |
            STATE_STORE_COUNTERFACTUAL | STATE_STORE_KNOWLEDGE_GRAPH |
            STATE_STORE_LEARNING));
    assert((report.missing_mask & (STATE_STORE_SEMANTIC_WEB | STATE_STORE_LTM)) ==
           (STATE_STORE_SEMANTIC_WEB | STATE_STORE_LTM));
    assert(ltm_init_calls == 1);
    assert(ltm_reload_calls == 1);
    assert(graph_reload_calls == 1);
    assert(cognition_load_calls == 1 && merge_calls == 1 && load_calls[1] == 1 &&
           load_calls[2] == 1 && load_calls[3] == 1 && load_calls[4] == 1 &&
           load_calls[5] == 1);
    /* Stage D: a clean web load reports no warnings. */
    assert(report.warning_mask == 0);

    /* Stage D: skipped web lines are a warning, not a failure. */
    web_skipped_lines = 3;
    assert(state_manager_reload(&state, &report) == 0);
    assert((report.warning_mask & STATE_STORE_SEMANTIC_WEB) != 0);
    assert(report.failed_mask == 0);
    web_skipped_lines = 0;

    load_knowledge_result = -1;
    assert(state_manager_reload(&state, &report) == -1);
    assert(report.failed_mask == STATE_STORE_KNOWLEDGE);
    assert((report.loaded_mask & STATE_STORE_KNOWLEDGE) == 0);
    load_knowledge_result = 0;

    load_memory_result = AGI_ERR_IO;
    assert(state_manager_reload(&state, &report) == -1);
    assert(report.failed_mask == STATE_STORE_MEMORY);
    load_memory_result = 0;

    /* Milestone D (D2): a learning.dat load failure is reported
     * the same way. */
    load_learning_result = -1;
    assert(state_manager_reload(&state, &report) == -1);
    assert(report.failed_mask == STATE_STORE_LEARNING);
    load_learning_result = 0;

    save_episodic_result = -1;
    assert(state_manager_save(&state, &report) == -1);
    assert(report.failed_mask == STATE_STORE_EPISODIC);
    assert((report.saved_mask &
            (STATE_STORE_COGNITION | STATE_STORE_KNOWLEDGE | STATE_STORE_MEMORY |
             STATE_STORE_WORKING_MEMORY | STATE_STORE_COUNTERFACTUAL |
             STATE_STORE_SEMANTIC_WEB | STATE_STORE_LTM | STATE_STORE_KNOWLEDGE_GRAPH |
             STATE_STORE_LEARNING)) ==
           (STATE_STORE_COGNITION | STATE_STORE_KNOWLEDGE | STATE_STORE_MEMORY |
            STATE_STORE_WORKING_MEMORY | STATE_STORE_COUNTERFACTUAL |
            STATE_STORE_SEMANTIC_WEB | STATE_STORE_LTM | STATE_STORE_KNOWLEDGE_GRAPH |
            STATE_STORE_LEARNING));
    for (int i = 0; i < 9; ++i) assert(save_calls[i] == 1);
    assert(cognition_save_calls == 1);
    save_episodic_result = 0;

    /* Milestone D (D2): a learning.dat save failure is reported
     * the same way. */
    save_learning_result = -1;
    assert(state_manager_save(&state, &report) == -1);
    assert(report.failed_mask == STATE_STORE_LEARNING);
    save_learning_result = 0;

    remove_snapshots();
    return 0;
}
