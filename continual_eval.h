#ifndef CONTINUAL_EVAL_H
#define CONTINUAL_EVAL_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/*
 * Continual-learning measurement harness (frontier slice 6).
 *
 * Measurement only: this substrate quantifies retention and transfer
 * over a task sequence so a later decay-protection ruling has numbers.
 * It changes no decay policy, promotes no knowledge, and trains
 * nothing. Decay policy stays owner-gated; this harness does not
 * pre-empt it.
 *
 * Input is an accuracy matrix R[i][j]: performance on task j after
 * learning stage i, recorded as counts (correct / abstained / total).
 * Abstentions stay in the denominator -- an abstention is counted,
 * never silently dropped or scored as correct. All rates are integer
 * permille (parts per thousand) so results are exact and portable.
 *
 * Metrics (standard continual-learning definitions):
 *   average accuracy   mean over tasks of R[n-1][j]
 *   backward transfer  mean over j<n-1 of R[n-1][j] - R[j][j]
 *                      (negative: later learning hurt earlier tasks)
 *   forward transfer   mean over j>0 of R[j-1][j] - baseline[j]
 *                      (performance on a task before learning it,
 *                      against a caller-declared baseline)
 *   forgetting[j]      max over k in [j, n-2] of R[k][j] - R[n-1][j],
 *                      floored at 0
 *   retention[j]       R[n-1][j] / R[j][j] in permille, -1 when the
 *                      diagonal is 0 (ratio undefined, not 0 or 1000)
 *
 * Every matrix must declare whether it is synthetic. The generator
 * below always marks its output synthetic; a report carries the flag
 * through so synthetic numbers can never be quoted as measured ones.
 *
 * Everything fails closed: invalid counts, out-of-range task counts,
 * and non-finite-free integer overflow paths are rejected with
 * outputs untouched. Infrastructure beside spatial_map/platonic,
 * not a registered module; no production caller yet.
 */

#define CONTINUAL_MAX_TASKS 32
#define CONTINUAL_PERMILLE 1000

typedef enum {
    CONTINUAL_OK = 0,
    CONTINUAL_ERR_INVALID = -1,
    CONTINUAL_ERR_RANGE = -2
} ContinualStatus;

typedef struct {
    uint32_t correct;
    uint32_t abstained; /* counted in total, never correct */
    uint32_t total;     /* must be > 0 */
} ContinualCell;

typedef struct {
    uint8_t task_count; /* 1..CONTINUAL_MAX_TASKS */
    bool synthetic;     /* caller-declared; generator forces true */
    /* cells[stage][task]; only the task_count x task_count block is read */
    ContinualCell cells[CONTINUAL_MAX_TASKS][CONTINUAL_MAX_TASKS];
    /* Caller-declared pre-learning baseline per task, permille 0..1000.
     * Used only for forward transfer. */
    uint16_t baseline_permille[CONTINUAL_MAX_TASKS];
} ContinualMatrix;

typedef struct {
    bool synthetic; /* carried from the matrix, never cleared */
    uint8_t task_count;
    int32_t average_accuracy_permille;
    int32_t backward_transfer_permille; /* 0 when task_count == 1 */
    bool forward_transfer_valid;        /* false when task_count == 1 */
    int32_t forward_transfer_permille;
    int32_t average_forgetting_permille; /* 0 when task_count == 1 */
    int32_t final_abstention_permille;   /* final row, all tasks */
    int32_t retention_permille[CONTINUAL_MAX_TASKS];  /* -1 = undefined */
    int32_t forgetting_permille[CONTINUAL_MAX_TASKS]; /* >= 0 */
    int32_t final_accuracy_permille[CONTINUAL_MAX_TASKS];
} ContinualReport;

/* Accuracy of one cell in permille, abstentions in the denominator.
 * Returns CONTINUAL_ERR_INVALID for a null/empty/inconsistent cell. */
ContinualStatus continual_cell_accuracy_permille(const ContinualCell *cell,
                                                 int32_t *out_permille);

/* Validate a matrix without computing anything. */
ContinualStatus continual_matrix_validate(const ContinualMatrix *matrix);

/* Compute the full report. On error *out is untouched. */
ContinualStatus continual_evaluate(const ContinualMatrix *matrix,
                                   ContinualReport *out);

/*
 * Deterministic synthetic task sequence, labelled synthetic.
 *
 * Each task is learned to a seeded diagonal accuracy; every later
 * stage interferes with earlier tasks by up to
 * interference_permille (0..1000) of their remaining accuracy, and
 * earlier stages transfer a seeded fraction toward later tasks.
 * Same seed + parameters => identical matrix on every platform
 * (integer LCG, no floating point). This generates fixtures for the
 * harness; it models no real learner and proves nothing about one.
 */
ContinualStatus continual_synthetic_generate(uint32_t seed,
                                             uint8_t task_count,
                                             uint16_t interference_permille,
                                             ContinualMatrix *out);

/*
 * Replay-set discipline: allocate a bounded replay budget across
 * tasks proportionally to their available exemplar counts, using
 * largest-remainder rounding with ties broken toward earlier tasks.
 * Deterministic; allocation never exceeds availability or budget,
 * and sums to min(budget, total available). On error out_alloc is
 * untouched. This selects counts only -- it stores no exemplars and
 * replays nothing.
 */
ContinualStatus continual_replay_allocate(const uint32_t *available,
                                          uint8_t task_count,
                                          uint32_t budget,
                                          uint32_t *out_alloc);

#endif /* CONTINUAL_EVAL_H */
