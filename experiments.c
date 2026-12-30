#include "experiments.h"
#include "memory_safety.h"
#include "module.h"
#include <limits.h>
#include <math.h>
#include <string.h>

static ExperimentsState state = {0};

void experiments_init(void* state_ptr) {
    ExperimentsState* ce = (ExperimentsState*)state_ptr;
    if (!ce) return;
    memset(ce, 0, sizeof(ExperimentsState));
    ce->next_id = 1;
}

void experiments_run(void* state_ptr) {
    (void)state_ptr;
}

void experiments_cleanup(void* state_ptr) {
    experiments_init(state_ptr);
}

static int experiments_field(const char* field, size_t size) {
    size_t i = 0;
    while (i < size && field[i] != '\0') i++;
    if (i == size || i == 0) return 0;
    for (i++; i < size; i++) {
        if (field[i] != '\0') return 0;
    }
    return 1;
}

static int experiments_state_valid(const ExperimentsState* ce) {
    if (!ce || ce->experiment_count < 0 ||
        ce->experiment_count > EXPERIMENTS_MAX ||
        ce->next_id < 1) {
        return 0;
    }
    for (int i = 0; i < ce->experiment_count; i++) {
        const Experiment* e = &ce->experiments[i];
        if (e->id <= 0 || e->id >= ce->next_id ||
            !experiments_field(e->name, sizeof(e->name)) ||
            !experiments_field(e->target_module,
                               sizeof(e->target_module)) ||
            !isfinite(e->baseline_score) ||
            (e->candidate_score != -1.0f &&
             !isfinite(e->candidate_score)) ||
            e->status < EXPERIMENT_DRAFT ||
            e->status > EXPERIMENT_ROLLED_BACK) {
            return 0;
        }
        for (int j = 0; j < i; j++) {
            if (ce->experiments[j].id == e->id ||
                (strcmp(ce->experiments[j].name, e->name) == 0 &&
                 strcmp(ce->experiments[j].target_module,
                        e->target_module) == 0)) {
                return 0;
            }
        }
    }
    return 1;
}

int experiments_create(ExperimentsState* ce, const char* name, const char* target_module, float baseline_score) {
    if (!experiments_state_valid(ce) || !name || name[0] == '\0' ||
        strlen(name) >= sizeof(ce->experiments[0].name) ||
        !target_module || target_module[0] == '\0' ||
        strlen(target_module) >=
            sizeof(ce->experiments[0].target_module) ||
        !isfinite(baseline_score) ||
        ce->experiment_count >= EXPERIMENTS_MAX ||
        ce->next_id == INT_MAX) return -1;
    for (int i = 0; i < ce->experiment_count; i++) {
        if (strcmp(ce->experiments[i].name, name) == 0 &&
            strcmp(ce->experiments[i].target_module,
                   target_module) == 0) {
            return -1;
        }
    }
    Experiment* e = &ce->experiments[ce->experiment_count++];
    e->id = ce->next_id++;
    safe_strcpy(e->name, name, sizeof(e->name));
    safe_strcpy(e->target_module, target_module, sizeof(e->target_module));
    e->baseline_score = baseline_score;
    e->candidate_score = -1.0f;   /* unreported until complete */
    e->status = EXPERIMENT_DRAFT;
    e->snapshot_path[0] = '\0';
    return e->id;
}

int experiments_complete(ExperimentsState* ce, int id, float candidate_score) {
    if (!experiments_state_valid(ce) || id <= 0 ||
        !isfinite(candidate_score)) return -1;
    for (int i = 0; i < ce->experiment_count; i++) {
        if (ce->experiments[i].id == id) {
            if (ce->experiments[i].status != EXPERIMENT_DRAFT &&
                ce->experiments[i].status != EXPERIMENT_RUNNING) {
                return -1;
            }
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
    safe_strcpy(e->snapshot_path, snapshot_path, sizeof(e->snapshot_path));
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

int experiments_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(ExperimentsReportMsg)) {
        return -1;
    }
    ExperimentsReportMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    ExperimentsState* ce = &state;
    if (!experiments_state_valid(ce) ||
        !experiments_field(payload.name, sizeof(payload.name)) ||
        !experiments_field(payload.target_module,
                           sizeof(payload.target_module)) ||
        !isfinite(payload.baseline_score) ||
        payload.candidate_score != -1.0f ||
        payload.status != EXPERIMENT_DRAFT ||
        payload.experiment_count != ce->experiment_count + 1 ||
        ce->experiment_count >= EXPERIMENTS_MAX ||
        ce->next_id == INT_MAX ||
        payload.next_id != ce->next_id + 1) {
        return -1;
    }
    for (int i = 0; i < ce->experiment_count; i++) {
        if (strcmp(ce->experiments[i].name, payload.name) == 0 &&
            strcmp(ce->experiments[i].target_module,
                   payload.target_module) == 0) {
            return -1;
        }
    }
    Experiment* e = &ce->experiments[ce->experiment_count++];
    memset(e, 0, sizeof(*e));
    e->id = ce->next_id++;
    safe_strcpy(e->name, payload.name, sizeof(e->name));
    safe_strcpy(e->target_module, payload.target_module, sizeof(e->target_module));
    e->baseline_score = payload.baseline_score;
    e->candidate_score = -1.0f;
    e->status = EXPERIMENT_DRAFT;
    return 0;
}

ExperimentsState* experiments_module_state(void) {
    return &state;
}

Module* experiments_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "experiments", &state, experiments_init, experiments_run, experiments_cleanup);
    }
    return &m;
}
