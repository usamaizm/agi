#include "experiments.h"
#include "module.h"
#include <string.h>
#include <stdio.h>
#include <time.h>

static ExperimentsState state = {0};

void experiments_init(void* state_ptr) {
    ExperimentsState* ce = (ExperimentsState*)state_ptr;
    if (!ce) return;
    memset(ce, 0, sizeof(ExperimentsState));
    ce->next_id = 1;
    printf("[Experiment] Module initialized\n");
}

void experiments_run(void* state_ptr) {
    (void)state_ptr;
}

void experiments_cleanup(void* state_ptr) {
    (void)state_ptr;
}

int experiments_create(ExperimentsState* ce, const char* name, const char* target_module, float baseline_score) {
    if (!ce || !name || !target_module || ce->experiment_count >= EXPERIMENTS_MAX) return -1;
    Experiment* e = &ce->experiments[ce->experiment_count++];
    e->id = ce->next_id++;
    strncpy(e->name, name, sizeof(e->name) - 1);
    e->name[sizeof(e->name) - 1] = '\0';
    strncpy(e->target_module, target_module, sizeof(e->target_module) - 1);
    e->target_module[sizeof(e->target_module) - 1] = '\0';
    e->baseline_score = baseline_score;
    e->candidate_score = baseline_score;
    e->status = EXPERIMENT_DRAFT;
    e->snapshot_path[0] = '\0';
    return e->id;
}

int experiments_complete(ExperimentsState* ce, int id, float candidate_score) {
    if (!ce || id <= 0) return -1;
    for (int i = 0; i < ce->experiment_count; i++) {
        if (ce->experiments[i].id == id) {
            ce->experiments[i].candidate_score = candidate_score;
            ce->experiments[i].status = EXPERIMENT_COMPLETE;
            return 0;
        }
    }
    return -1;
}

static Experiment* experiments_find(ExperimentsState* ce, int id) {
    if (!ce || id <= 0) return NULL;
    for (int i = 0; i < ce->experiment_count; i++) {
        if (ce->experiments[i].id == id) return &ce->experiments[i];
    }
    return NULL;
}

int experiments_attach_snapshot(ExperimentsState* ce, int id, const char* snapshot_path) {
    Experiment* e = experiments_find(ce, id);
    if (!e || !snapshot_path || !snapshot_path[0]) return -1;
    if (e->status == EXPERIMENT_ROLLED_BACK) return -1;
    if (strlen(snapshot_path) >= sizeof(e->snapshot_path)) return -1;
    strcpy(e->snapshot_path, snapshot_path);
    return 0;
}

int experiments_rollback(ExperimentsState* ce, int id,
                         LearningState* learning,
                         curiosity_state* curiosity,
                         MetacognitionState* meta) {
    Experiment* e = experiments_find(ce, id);
    if (!e || !learning) return -1;
    if (e->status == EXPERIMENT_ROLLED_BACK) return -1;
    if (!e->snapshot_path[0]) return -1;
    /* Snapshot read validates into a candidate first: on failure
     * the live store is untouched and the experiment keeps its
     * prior status, so a corrupt snapshot can never half-apply. */
    if (learning_snapshot_read(learning, curiosity, meta,
                               e->snapshot_path) != 0) {
        return -1;
    }
    e->status = EXPERIMENT_ROLLED_BACK;
    return 0;
}

const Experiment* experiments_latest(ExperimentsState* ce) {
    if (!ce || ce->experiment_count == 0) return NULL;
    return &ce->experiments[ce->experiment_count - 1];
}

ExperimentsState* experiments_module_state(void) {
    return &state;
}

Module* experiments_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "controlled_experiment", &state, experiments_init, experiments_run, experiments_cleanup);
    }
    return &m;
}
