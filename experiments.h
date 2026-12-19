#ifndef EXPERIMENT_H
#define EXPERIMENT_H

#include "module.h"
#include "port.h"
#include <stdint.h>
#include "learning_persistence.h"

#define EXPERIMENTS_MAX 64

typedef enum {
    EXPERIMENT_DRAFT = 0,
    EXPERIMENT_RUNNING,
    EXPERIMENT_COMPLETE,
    EXPERIMENT_ROLLED_BACK
} ExperimentStatus;

typedef struct {
    int id;
    char name[48];
    char target_module[32];
    float baseline_score;
    float candidate_score;
    ExperimentStatus status;
    /* Path of the pre-experiment learning snapshot (written via
     * learning_snapshot_write before the experiment's changes are
     * applied), or empty if none was attached. Rollback restores
     * exactly this snapshot; it is never guessed or defaulted. */
    char snapshot_path[128];
} Experiment;

typedef struct {
    Experiment experiments[EXPERIMENTS_MAX];
    int experiment_count;
    int next_id;
} ExperimentsState;

void experiments_init(void* state);
void experiments_run(void* state);
void experiments_cleanup(void* state);

int experiments_create(ExperimentsState* ce, const char* name, const char* target_module, float baseline_score);
int experiments_complete(ExperimentsState* ce, int id, float candidate_score);
const Experiment* experiments_latest(ExperimentsState* ce);

/* Milestone D (D4): experiment rollback. The caller writes a
 * pre-experiment snapshot with learning_snapshot_write and attaches
 * its path here; experiments_rollback then restores that snapshot
 * into the live learning store and marks the experiment
 * EXPERIMENT_ROLLED_BACK. Rollback is explicit and human/system
 * invoked only -- nothing here triggers it automatically, and it
 * restores the learning store only, never knowledge-graph
 * assertions.
 *
 * Honest status: 0 on success; -1 with no state changed when the
 * experiment is unknown, already rolled back, has no snapshot
 * attached, or the snapshot is missing/corrupt (the snapshot read
 * validates into a candidate first, so live state stays untouched
 * and the experiment keeps its prior status). */
int experiments_attach_snapshot(ExperimentsState* ce, int id, const char* snapshot_path);
int experiments_rollback(ExperimentsState* ce, int id,
                         LearningState* learning,
                         curiosity_state* curiosity,
                         MetacognitionState* meta);

/* Binary MSG_NOTIFY payload: appends the producer-reported
 * draft experiment exactly. status must be
 * EXPERIMENT_DRAFT and candidate_score must be -1
 * (unreported): a report claiming completion, rollback,
 * or a candidate score rejects untouched — completing and
 * rolling back stay explicit caller actions.
 * experiment_count/next_id must name the totals after the
 * append. Nothing runs by message. */
typedef struct {
    char name[48];
    char target_module[32];
    float baseline_score;
    float candidate_score;
    int32_t status;
    int32_t experiment_count;
    int32_t next_id;
} ExperimentsReportMsg;

/* Real handler (dummy-handler tranche 42): MSG_NOTIFY
 * ExperimentsReportMsg appends the producer-reported
 * draft. Unknown types and malformed payloads reject
 * (-1) with state untouched. */
int experiments_handle_message(const Message* msg);

ExperimentsState* experiments_module_state(void);
Module* experiments_module(void);

#endif
