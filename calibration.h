#ifndef CALIBRATION_H
#define CALIBRATION_H

/*
 * calibration.h — the honesty ledger.
 *
 * Append-only record of (confidence, outcome) pairs with Brier score
 * and reliability bins (evolution research §16.6/§5.4). Pure
 * measurement: no policy, no decisions — metacognition reads this
 * and decides.
 *
 * In-memory ledger with fixed capacity; when full, records are
 * refused with AGI_ERR_FULL (counted in dropped_full) — never
 * silently overwritten. Optional append-only file persistence: set a
 * path with calibration_set_persist_path() and every record appends
 * one checked line ("id confidence outcome source"); the file is
 * only ever appended to, never rewritten whole (the semantic_web.dat
 * anti-pattern this design avoids). calibration_load() reads the
 * file back into the ledger. Source names must not contain spaces
 * (they are module names).
 *
 * calibration_brier() returns -1.0f when there are no records: a
 * Brier score over zero predictions means nothing, and 0.0 would
 * falsely claim perfection. Consumers check calibration_count().
 */

#include "module.h"
#include "error.h"
#include <stdint.h>

#define CALIBRATION_MAX_RECORDS 4096
#define CALIBRATION_SOURCE_MAX 32

typedef struct {
    long prediction_id;
    float confidence;      /* [0,1] */
    int outcome;           /* 0 or 1 */
    char source[CALIBRATION_SOURCE_MAX];
    int64_t recorded_ms;
} CalibrationRecord;

typedef struct {
    CalibrationRecord records[CALIBRATION_MAX_RECORDS];
    int count;
    char persist_path[256];
    long dropped_full;     /* records refused because the ledger was full */
} CalibrationState;

void calibration_init(void* state);
void calibration_run(void* state);
void calibration_cleanup(void* state);

agi_status calibration_record(long prediction_id, float confidence, int outcome, const char* source_module);
float calibration_brier(void);                          /* -1.0f when no records */
float calibration_brier_for(const char* source_module); /* -1.0f when none for source */
int calibration_reliability(float* bins_out, int bin_count);  /* per-bin accuracy; -1.0f = empty bin */
long calibration_count(void);
long calibration_count_for(const char* source_module);
agi_status calibration_set_persist_path(const char* path);    /* NULL disables */
agi_status calibration_load(void);

CalibrationState* calibration_module_state(void);
Module* calibration_module(void);

#endif
