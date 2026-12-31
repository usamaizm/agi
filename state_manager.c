#include "state_manager.h"

#include "persistence.h"
#include "cognition_persistence.h"
#include "semantic_web.h"
#include "long_term_memory.h"
#include "knowledge_graph.h"
#include "learning.h"
#include "learning_persistence.h"
#include "curiosity.h"
#include "metacognition.h"

#include <stdio.h>
#include <stddef.h>
#include <errno.h>

static int ltm_init_attempted;
static int ltm_loaded_from_disk;
static agi_status ltm_init_status = AGI_OK;
static int semantic_web_load_checked;
static int semantic_web_loaded_from_disk;

static int state_file_status(const char *path) {
    errno = 0;
    FILE *file = fopen(path, "rb");
    if (file) {
        if (fclose(file) != 0) return -1;
        return 1;
    }
    return errno == ENOENT ? 0 : -1;
}

static void report_reset(StatePersistenceReport *report) {
    if (report) {
        report->loaded_mask = 0;
        report->missing_mask = 0;
        report->failed_mask = 0;
        report->saved_mask = 0;
        report->warning_mask = 0;
    }
}

int state_manager_bind(AGIState *state) {
    if (!state) return -1;
    state->cognition = cognition_module_state();
    state->knowledge = knowledge_module_state();
    state->memory = memory_module_state();
    state->working_memory = working_memory_module_state();
    state->episodic_memory = episodic_memory_module_state();
    state->counter_factual = counter_factual_module_state();
    return (state->cognition && state->knowledge && state->memory &&
            state->working_memory && state->episodic_memory &&
            state->counter_factual) ? 0 : -1;
}

int state_manager_load(AGIState *state, StatePersistenceReport *report) {
    static const struct { const char *path; uint32_t bit; } files[] = {
        { "cognition.dat", STATE_STORE_COGNITION },
        { "memory.dat", STATE_STORE_MEMORY },
        { "wm.dat", STATE_STORE_WORKING_MEMORY },
        { "episodes.dat", STATE_STORE_EPISODIC },
        { "counterfactuals.dat", STATE_STORE_COUNTERFACTUAL },
        /* Milestone D (D2): the learning store. A missing
         * learning.dat on first run is reported as missing, not a
         * failure, like the other stores. */
        { "learning.dat", STATE_STORE_LEARNING }
    };
    if (!state || !state->memory || !state->working_memory ||
        !state->episodic_memory || !state->counter_factual ||
        !state->knowledge || !state->cognition) return -1;

    report_reset(report);
    uint32_t failures = 0;

    /* knowledge_init() loads this store before the coordinator runs.
     * Do not load it again here: knowledge_load() replaces the live
     * list. The append-safe knowledge_load_merge() is the reload
     * command's API (state_manager_reload). */
    int knowledge_status = state_file_status("knowledge.dat");
    if (knowledge_status == 0) {
        if (report) report->missing_mask |= STATE_STORE_KNOWLEDGE;
    } else if (knowledge_status < 0) {
        failures |= STATE_STORE_KNOWLEDGE;
        if (report) report->failed_mask |= STATE_STORE_KNOWLEDGE;
    } else if (state->knowledge->load_status != 0) {
        failures |= STATE_STORE_KNOWLEDGE;
        if (report) report->failed_mask |= STATE_STORE_KNOWLEDGE;
    } else if (report) {
        report->loaded_mask |= STATE_STORE_KNOWLEDGE;
    }

    /* semantic_web is initialized by init.c before the state manager runs.
     * Its loader has a strict parse-status contract (Stage C):
     * semantic_web_load_status() reports skipped lines, and a load
     * with skipped lines is recorded in warning_mask — loaded with
     * warnings is distinguishable from loaded clean and from failed. */
    int semantic_status = state_file_status("semantic_web.dat");
    if (!semantic_web_load_checked) {
        semantic_web_load_checked = 1;
        semantic_web_loaded_from_disk = semantic_status > 0;
    }
    if (semantic_status < 0) {
        failures |= STATE_STORE_SEMANTIC_WEB;
        if (report) report->failed_mask |= STATE_STORE_SEMANTIC_WEB;
    } else if (!semantic_web_loaded_from_disk) {
        if (report) report->missing_mask |= STATE_STORE_SEMANTIC_WEB;
    } else if (report) {
        report->loaded_mask |= STATE_STORE_SEMANTIC_WEB;
    }
    if (semantic_web_load_status().skipped_lines > 0) {
        if (report) report->warning_mask |= STATE_STORE_SEMANTIC_WEB;
    }

    /* Initialize LTM even on first run so later saves can create ltm.dat.
     * Load only counts the file present at initialization; re-reading
     * is the reload command's job (state_manager_reload, ltm_reload). */
    int ltm_file_status = state_file_status("ltm.dat");
    if (!ltm_init_attempted) {
        ltm_init_status = ltm_init();
        ltm_init_attempted = 1;
        ltm_loaded_from_disk = ltm_file_status > 0 && ltm_init_status == AGI_OK;
    }
    if (ltm_init_status != AGI_OK || ltm_file_status < 0) {
        failures |= STATE_STORE_LTM;
        if (report) report->failed_mask |= STATE_STORE_LTM;
    } else if (!ltm_loaded_from_disk) {
        if (report) report->missing_mask |= STATE_STORE_LTM;
    } else if (report) {
        report->loaded_mask |= STATE_STORE_LTM;
    }
    int graph_status = knowledge_graph_load_status();
    if (graph_status > 0) {
        if (report) report->loaded_mask |= STATE_STORE_KNOWLEDGE_GRAPH;
    } else if (graph_status == 0) {
        if (report) report->missing_mask |= STATE_STORE_KNOWLEDGE_GRAPH;
    } else {
        failures |= STATE_STORE_KNOWLEDGE_GRAPH;
        if (report) report->failed_mask |= STATE_STORE_KNOWLEDGE_GRAPH;
    }

    for (size_t i = 0; i < sizeof(files) / sizeof(files[0]); ++i) {
        int status = state_file_status(files[i].path);
        if (status == 0) {
            if (report) report->missing_mask |= files[i].bit;
            continue;
        }
        if (status < 0) {
            failures |= files[i].bit;
            if (report) report->failed_mask |= files[i].bit;
            continue;
        }
        int result = -1;
        switch (files[i].bit) {
            case STATE_STORE_COGNITION:
                result = cognition_load(state->cognition, files[i].path);
                break;
            case STATE_STORE_MEMORY:
                result = memory_load(state->memory, files[i].path);
                break;
            case STATE_STORE_WORKING_MEMORY:
                result = wm_load(state->working_memory, files[i].path);
                break;
            case STATE_STORE_EPISODIC:
                result = episodic_load(state->episodic_memory, files[i].path);
                break;
            case STATE_STORE_COUNTERFACTUAL:
                result = counter_factual_load(state->counter_factual, files[i].path);
                break;
            case STATE_STORE_LEARNING:
                result = learning_load(learning_module_state(), curiosity_get(),
                                      metacognition_module_state(), files[i].path);
                break;
            default: break;
        }
        if (result == 0) {
            if (report) report->loaded_mask |= files[i].bit;
        } else {
            failures |= files[i].bit;
            if (report) report->failed_mask |= files[i].bit;
        }
    }
    return failures ? -1 : 0;
}

int state_manager_reload(AGIState *state, StatePersistenceReport *report) {
    if (!state || !state->knowledge) return -1;
    int result = state_manager_load(state, report);
    int knowledge_status = state_file_status("knowledge.dat");
    if (knowledge_status > 0) {
        /* A reload merges: facts learned since startup survive a
         * reload instead of being replaced by the file (design §9).
         * knowledge_load_merge returns the merged count, or -1. */
        if (knowledge_load_merge(state->knowledge) >= 0) {
            if (report) {
                report->loaded_mask |= STATE_STORE_KNOWLEDGE;
                report->missing_mask &= ~(uint32_t)STATE_STORE_KNOWLEDGE;
            }
        } else {
            if (report) {
                report->loaded_mask &= ~(uint32_t)STATE_STORE_KNOWLEDGE;
                report->missing_mask &= ~(uint32_t)STATE_STORE_KNOWLEDGE;
                report->failed_mask |= STATE_STORE_KNOWLEDGE;
            }
            result = -1;
        }
    } else if (knowledge_status < 0) {
        if (report) {
            report->loaded_mask &= ~(uint32_t)STATE_STORE_KNOWLEDGE;
            report->missing_mask &= ~(uint32_t)STATE_STORE_KNOWLEDGE;
            report->failed_mask |= STATE_STORE_KNOWLEDGE;
        }
        result = -1;
    }
    if (knowledge_graph_reload() == 0) {
        int graph_status = knowledge_graph_load_status();
        if (report) {
            report->failed_mask &= ~(uint32_t)STATE_STORE_KNOWLEDGE_GRAPH;
            if (graph_status > 0) {
                report->loaded_mask |= STATE_STORE_KNOWLEDGE_GRAPH;
                report->missing_mask &= ~(uint32_t)STATE_STORE_KNOWLEDGE_GRAPH;
            } else if (graph_status == 0) {
                report->loaded_mask &= ~(uint32_t)STATE_STORE_KNOWLEDGE_GRAPH;
                report->missing_mask |= STATE_STORE_KNOWLEDGE_GRAPH;
            } else {
                report->failed_mask |= STATE_STORE_KNOWLEDGE_GRAPH;
                result = -1;
            }
        } else if (graph_status < 0) result = -1;
    } else {
        if (report) report->failed_mask |= STATE_STORE_KNOWLEDGE_GRAPH;
        result = -1;
    }
    /* LTM now has a reload API (design §9): re-read ltm.dat when the
     * store was initialized. A missing file is not an error; a failed
     * reload keeps the live pool and is reported. */
    if (ltm_init_attempted && ltm_init_status == AGI_OK) {
        if (ltm_reload() == AGI_OK) {
            int ltm_file_status = state_file_status("ltm.dat");
            if (report) {
                if (ltm_file_status > 0) {
                    report->loaded_mask |= STATE_STORE_LTM;
                    report->missing_mask &= ~(uint32_t)STATE_STORE_LTM;
                } else if (ltm_file_status == 0) {
                    report->loaded_mask &= ~(uint32_t)STATE_STORE_LTM;
                    report->missing_mask |= STATE_STORE_LTM;
                } else {
                    report->failed_mask |= STATE_STORE_LTM;
                    result = -1;
                }
            } else if (ltm_file_status < 0) result = -1;
        } else {
            if (report) report->failed_mask |= STATE_STORE_LTM;
            result = -1;
        }
    }
    return result;
}

int state_manager_save(AGIState *state, StatePersistenceReport *report) {
    if (!state || !state->memory || !state->working_memory ||
        !state->episodic_memory || !state->counter_factual ||
        !state->knowledge || !state->cognition) return -1;
    report_reset(report);
    struct SaveResult { uint32_t bit; int result; } results[] = {
        { STATE_STORE_COGNITION, cognition_save(state->cognition, "cognition.dat") },
        { STATE_STORE_KNOWLEDGE, knowledge_save(state->knowledge) },
        { STATE_STORE_MEMORY, memory_save(state->memory, NULL) },
        { STATE_STORE_WORKING_MEMORY, wm_save(state->working_memory, NULL) },
        { STATE_STORE_EPISODIC, episodic_save(state->episodic_memory, NULL) },
        { STATE_STORE_COUNTERFACTUAL, counter_factual_save(state->counter_factual, NULL) },
        { STATE_STORE_SEMANTIC_WEB, semantic_web_save() },
        { STATE_STORE_LTM, (ltm_init_attempted && ltm_init_status == AGI_OK && ltm_save() == AGI_OK) ? 0 : -1 },
        { STATE_STORE_KNOWLEDGE_GRAPH, kg_save("knowledge_graph.dat") },
        /* Milestone D (D2): the learning store. */
        { STATE_STORE_LEARNING, learning_save(learning_module_state(), curiosity_get(),
                                             metacognition_module_state(), "learning.dat") }
    };
    uint32_t failures = 0;
    for (size_t i = 0; i < sizeof(results) / sizeof(results[0]); ++i) {
        if (results[i].result == 0) {
            if (report) report->saved_mask |= results[i].bit;
        } else failures |= results[i].bit;
    }
    if (report) report->failed_mask = failures;
    return failures ? -1 : 0;
}
