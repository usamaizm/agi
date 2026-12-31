#include "continual_eval.h"

#include <string.h>

/* Round half away from zero for possibly-negative numerators. */
static int32_t div_round(int64_t numerator, int64_t denominator) {
    if (numerator >= 0) {
        return (int32_t)((numerator + denominator / 2) / denominator);
    }
    return -(int32_t)((-numerator + denominator / 2) / denominator);
}

static bool cell_valid(const ContinualCell *cell) {
    if (cell->total == 0) {
        return false;
    }
    /* correct + abstained <= total, checked without overflow. */
    if (cell->correct > cell->total) {
        return false;
    }
    if (cell->abstained > cell->total - cell->correct) {
        return false;
    }
    return true;
}

ContinualStatus continual_cell_accuracy_permille(const ContinualCell *cell,
                                                 int32_t *out_permille) {
    if (cell == NULL || out_permille == NULL || !cell_valid(cell)) {
        return CONTINUAL_ERR_INVALID;
    }
    *out_permille = div_round((int64_t)cell->correct * CONTINUAL_PERMILLE,
                              (int64_t)cell->total);
    return CONTINUAL_OK;
}

ContinualStatus continual_matrix_validate(const ContinualMatrix *matrix) {
    if (matrix == NULL) {
        return CONTINUAL_ERR_INVALID;
    }
    if (matrix->task_count == 0 || matrix->task_count > CONTINUAL_MAX_TASKS) {
        return CONTINUAL_ERR_RANGE;
    }
    for (uint8_t i = 0; i < matrix->task_count; i++) {
        if (matrix->baseline_permille[i] > CONTINUAL_PERMILLE) {
            return CONTINUAL_ERR_RANGE;
        }
        for (uint8_t j = 0; j < matrix->task_count; j++) {
            if (!cell_valid(&matrix->cells[i][j])) {
                return CONTINUAL_ERR_INVALID;
            }
        }
    }
    return CONTINUAL_OK;
}

ContinualStatus continual_evaluate(const ContinualMatrix *matrix,
                                   ContinualReport *out) {
    if (out == NULL) {
        return CONTINUAL_ERR_INVALID;
    }
    ContinualStatus status = continual_matrix_validate(matrix);
    if (status != CONTINUAL_OK) {
        return status;
    }
    const uint8_t n = matrix->task_count;

    int32_t acc[CONTINUAL_MAX_TASKS][CONTINUAL_MAX_TASKS];
    for (uint8_t i = 0; i < n; i++) {
        for (uint8_t j = 0; j < n; j++) {
            /* Validated above; cannot fail. */
            (void)continual_cell_accuracy_permille(&matrix->cells[i][j],
                                                   &acc[i][j]);
        }
    }

    ContinualReport report;
    memset(&report, 0, sizeof(report));
    report.synthetic = matrix->synthetic;
    report.task_count = n;

    int64_t final_sum = 0;
    uint64_t abstained_sum = 0;
    uint64_t total_sum = 0;
    for (uint8_t j = 0; j < n; j++) {
        report.final_accuracy_permille[j] = acc[n - 1][j];
        final_sum += acc[n - 1][j];
        abstained_sum += matrix->cells[n - 1][j].abstained;
        total_sum += matrix->cells[n - 1][j].total;

        if (acc[j][j] == 0) {
            report.retention_permille[j] = -1; /* undefined, not zero */
        } else {
            report.retention_permille[j] =
                div_round((int64_t)acc[n - 1][j] * CONTINUAL_PERMILLE,
                          (int64_t)acc[j][j]);
        }

        int32_t best_before_final = acc[j][j];
        for (uint8_t k = j; k + 1 < n; k++) {
            if (acc[k][j] > best_before_final) {
                best_before_final = acc[k][j];
            }
        }
        int32_t forgetting = best_before_final - acc[n - 1][j];
        report.forgetting_permille[j] = forgetting > 0 ? forgetting : 0;
    }
    report.average_accuracy_permille = div_round(final_sum, n);
    report.final_abstention_permille =
        div_round((int64_t)abstained_sum * CONTINUAL_PERMILLE,
                  (int64_t)total_sum);

    if (n == 1) {
        report.backward_transfer_permille = 0;
        report.average_forgetting_permille = 0;
        report.forward_transfer_valid = false;
        report.forward_transfer_permille = 0;
    } else {
        int64_t bwt_sum = 0;
        int64_t forgetting_sum = 0;
        for (uint8_t j = 0; j + 1 < n; j++) {
            bwt_sum += (int64_t)acc[n - 1][j] - acc[j][j];
            forgetting_sum += report.forgetting_permille[j];
        }
        report.backward_transfer_permille = div_round(bwt_sum, n - 1);
        report.average_forgetting_permille =
            div_round(forgetting_sum, n - 1);

        int64_t fwt_sum = 0;
        for (uint8_t j = 1; j < n; j++) {
            fwt_sum += (int64_t)acc[j - 1][j] - matrix->baseline_permille[j];
        }
        report.forward_transfer_valid = true;
        report.forward_transfer_permille = div_round(fwt_sum, n - 1);
    }

    *out = report;
    return CONTINUAL_OK;
}

/* Numerical Recipes LCG; integer-only, identical on every platform. */
static uint32_t lcg_next(uint32_t *state) {
    *state = *state * 1664525u + 1013904223u;
    return *state >> 8;
}

ContinualStatus continual_synthetic_generate(uint32_t seed,
                                             uint8_t task_count,
                                             uint16_t interference_permille,
                                             ContinualMatrix *out) {
    if (out == NULL) {
        return CONTINUAL_ERR_INVALID;
    }
    if (task_count == 0 || task_count > CONTINUAL_MAX_TASKS ||
        interference_permille > CONTINUAL_PERMILLE) {
        return CONTINUAL_ERR_RANGE;
    }

    ContinualMatrix matrix;
    memset(&matrix, 0, sizeof(matrix));
    matrix.task_count = task_count;
    matrix.synthetic = true; /* always; there is no way to clear it */

    uint32_t state = seed == 0 ? 0x9e3779b9u : seed;
    const uint32_t total = 1000; /* counts read directly as permille */

    /* Per-task diagonal (just-learned) accuracy, 700..950 permille,
     * and pre-learning baseline, 100..300 permille. */
    int32_t diagonal[CONTINUAL_MAX_TASKS];
    for (uint8_t j = 0; j < task_count; j++) {
        diagonal[j] = 700 + (int32_t)(lcg_next(&state) % 251u);
        matrix.baseline_permille[j] =
            (uint16_t)(100u + lcg_next(&state) % 201u);
    }

    for (uint8_t i = 0; i < task_count; i++) {
        for (uint8_t j = 0; j < task_count; j++) {
            int32_t acc;
            if (i == j) {
                acc = diagonal[j];
            } else if (i < j) {
                /* Forward transfer: partway from baseline to diagonal. */
                int32_t lift = (int32_t)(lcg_next(&state) % 401u); /* 0..400 */
                acc = matrix.baseline_permille[j] +
                      (diagonal[j] - matrix.baseline_permille[j]) * lift /
                          CONTINUAL_PERMILLE;
            } else {
                /* Interference: each later stage erodes a seeded
                 * fraction of what remains, scaled by the caller's
                 * interference parameter. Recomputed from the diagonal
                 * so the sequence is monotone non-increasing in i. */
                uint32_t s = (seed == 0 ? 0x9e3779b9u : seed) ^
                             (0x85ebca6bu * (uint32_t)(j + 1));
                acc = diagonal[j];
                for (uint8_t k = j; k < i; k++) {
                    int32_t erosion = (int32_t)(lcg_next(&s) % 1001u) *
                                      interference_permille /
                                      CONTINUAL_PERMILLE;
                    acc -= acc * erosion / CONTINUAL_PERMILLE;
                }
            }
            if (acc < 0) {
                acc = 0;
            }
            if (acc > CONTINUAL_PERMILLE) {
                acc = CONTINUAL_PERMILLE;
            }
            /* A fixed slice of the misses abstains instead of erring. */
            uint32_t misses = total - (uint32_t)acc;
            matrix.cells[i][j].correct = (uint32_t)acc;
            matrix.cells[i][j].abstained = misses / 4u;
            matrix.cells[i][j].total = total;
        }
    }

    *out = matrix;
    return CONTINUAL_OK;
}

ContinualStatus continual_replay_allocate(const uint32_t *available,
                                          uint8_t task_count,
                                          uint32_t budget,
                                          uint32_t *out_alloc) {
    if (available == NULL || out_alloc == NULL) {
        return CONTINUAL_ERR_INVALID;
    }
    if (task_count == 0 || task_count > CONTINUAL_MAX_TASKS) {
        return CONTINUAL_ERR_RANGE;
    }

    uint64_t total_available = 0;
    for (uint8_t j = 0; j < task_count; j++) {
        total_available += available[j];
    }
    uint64_t effective = budget < total_available ? budget : total_available;

    uint32_t alloc[CONTINUAL_MAX_TASKS] = {0};
    if (effective > 0 && total_available > 0) {
        /* Largest-remainder proportional allocation. */
        uint64_t remainder[CONTINUAL_MAX_TASKS];
        uint64_t assigned = 0;
        for (uint8_t j = 0; j < task_count; j++) {
            uint64_t exact = effective * (uint64_t)available[j];
            alloc[j] = (uint32_t)(exact / total_available);
            remainder[j] = exact % total_available;
            assigned += alloc[j];
        }
        /* Hand out the leftover one each, largest remainder first,
         * ties toward earlier tasks; never exceed availability. */
        while (assigned < effective) {
            int best = -1;
            for (uint8_t j = 0; j < task_count; j++) {
                if (alloc[j] >= available[j]) {
                    continue;
                }
                if (best < 0 || remainder[j] > remainder[best]) {
                    best = j;
                }
            }
            if (best < 0) {
                break; /* unreachable while assigned < effective */
            }
            alloc[best]++;
            remainder[best] = 0;
            assigned++;
        }
    }

    memcpy(out_alloc, alloc, sizeof(uint32_t) * task_count);
    return CONTINUAL_OK;
}
