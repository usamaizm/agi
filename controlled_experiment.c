#include "controlled_experiment.h"
#include "module.h"
#include "context.h"
#include <string.h>
#include <stdio.h>
#include <time.h>

static ControlledExperimentState state = {0};

void controlled_experiment_init(void* state_ptr) {
    ControlledExperimentState* ce = (ControlledExperimentState*)state_ptr;
    if (!ce) return;
    memset(ce, 0, sizeof(ControlledExperimentState));
    ce->next_id = 1;
    printf("[ControlledExperiment] Module initialized\n");
}

void controlled_experiment_run(void* state_ptr) {
    ControlledExperimentState* ce = (ControlledExperimentState*)state_ptr;
    SystemContext* ctx = agi_context();
    if (!ce || !ctx) return;

    for (int i = 0; i < ce->experiment_count; i++) {
        ControlledExperiment* e = &ce->experiments[i];
        if (e->status == CONTROLLED_EXPERIMENT_RUNNING) {
            if (e->candidate_score > e->baseline_score) {
                emit_action(ctx, ACTION_REWARD, (e->candidate_score - e->baseline_score) * 0.1f, 0);
            } else {
                emit_action(ctx, ACTION_PENALTY, (e->baseline_score - e->candidate_score) * 0.05f, 0);
            }
        } else if (e->status == CONTROLLED_EXPERIMENT_COMPLETE) {
            emit_action(ctx, ACTION_REWARD, 0.05f, 0);
        }
    }
}

void controlled_experiment_cleanup(void* state_ptr) {
    (void)state_ptr;
}

int controlled_experiment_create(ControlledExperimentState* ce, const char* name, const char* target_module, float baseline_score) {
    if (!ce || !name || !target_module || ce->experiment_count >= CONTROLLED_EXPERIMENT_MAX_EXPERIMENTS) return -1;
    ControlledExperiment* e = &ce->experiments[ce->experiment_count++];
    e->id = ce->next_id++;
    strncpy(e->name, name, sizeof(e->name) - 1);
    e->name[sizeof(e->name) - 1] = '\0';
    strncpy(e->target_module, target_module, sizeof(e->target_module) - 1);
    e->target_module[sizeof(e->target_module) - 1] = '\0';
    e->baseline_score = baseline_score;
    e->candidate_score = baseline_score;
    e->status = CONTROLLED_EXPERIMENT_DRAFT;
    return e->id;
}

int controlled_experiment_complete(ControlledExperimentState* ce, int id, float candidate_score) {
    if (!ce || id <= 0) return -1;
    for (int i = 0; i < ce->experiment_count; i++) {
        if (ce->experiments[i].id == id) {
            ce->experiments[i].candidate_score = candidate_score;
            ce->experiments[i].status = CONTROLLED_EXPERIMENT_COMPLETE;
            return 0;
        }
    }
    return -1;
}

const ControlledExperiment* controlled_experiment_latest(ControlledExperimentState* ce) {
    if (!ce || ce->experiment_count == 0) return NULL;
    return &ce->experiments[ce->experiment_count - 1];
}

ControlledExperimentState* controlled_experiment_module_state(void) {
    return &state;
}

Module* controlled_experiment_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "controlled_experiment", &state, controlled_experiment_init, controlled_experiment_run, controlled_experiment_cleanup);
    }
    return &m;
}
