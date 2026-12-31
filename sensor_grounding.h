#ifndef SENSOR_GROUNDING_H
#define SENSOR_GROUNDING_H

/*
 * sensor_grounding — lane AW: sensor grounding into the world model.
 *
 * A conditioned sensor Observation becomes one world_model fact in
 * the unified knowledge_base, under a caller-declared binding that
 * says which entity/predicate the sensor measures. Grounding is
 * epistemically conservative by construction:
 *
 *  - facts enter PROPOSED with basis NONE, always. A measurement is
 *    evidence offered to the promotion process, never knowledge by
 *    assertion; this module has no promote path at all.
 *  - confidence is exactly the observation's source-declared
 *    precision (0.0 = unmeasured, per observation.h); nothing is
 *    inferred, boosted, or clamped into plausibility.
 *  - the fact's validity instant is the measurement time
 *    (valid_from == valid_until == measured_ms): a reading grounds
 *    what was measured then, not a standing claim about now.
 *  - invalid, duplicate, stale (older than the newest grounded
 *    reading for the same entity/predicate/source), and conflicting
 *    (same instant, different value) readings are rejected and
 *    counted, with the store untouched. Nothing is truncated,
 *    guessed, or silently repaired.
 *
 * Not a registered stock module (registry count unchanged), beside
 * knowledge_base. Production caller: production_callers
 * (`agi ground`, built-in sensors). Honest limits: bindings are
 * caller-declared, not learned; values are rendered with %.6g so
 * distinct readings that render identically deduplicate; facts are
 * in-process only (knowledge_base has no persistence yet); no
 * spatial cell is claimed for a reading.
 */

#include <stdint.h>

#include "knowledge_base.h"
#include "observation.h"

#define SENSOR_GROUNDING_UNIT_MAX 24

/* Caller-declared meaning of one sensor. sensor_name must match
 * Observation.source exactly; unit may be empty. */
typedef struct {
    char sensor_name[OBSERVATION_SOURCE_MAX];
    char entity[KB_NAME_MAX];
    char predicate[KB_NAME_MAX];
    char unit[SENSOR_GROUNDING_UNIT_MAX];
} SensorGroundingBinding;

typedef struct {
    uint64_t grounded;
    uint64_t duplicates;
    uint64_t rejected_invalid;
    uint64_t rejected_stale;
    uint64_t rejected_conflict;
} SensorGroundingCounters;

/* Per-binding stream state: counters plus the last grounded
 * sequence number (0 = none / unsequenced). One state per binding;
 * reusing a state for a different sensor is rejected. */
typedef struct {
    char sensor_name[OBSERVATION_SOURCE_MAX];
    uint32_t last_seq;
    SensorGroundingCounters counters;
} SensorGroundingState;

typedef enum {
    SENSOR_GROUNDING_OK = 0,
    SENSOR_GROUNDING_DUPLICATE = 1, /* already recorded; *out_id set */
    SENSOR_GROUNDING_ERR_INVALID = -1,
    SENSOR_GROUNDING_ERR_STALE = -2,
    SENSOR_GROUNDING_ERR_CONFLICT = -3,
    SENSOR_GROUNDING_ERR_FULL = -4
} SensorGroundingResult;

void sensor_grounding_state_init(SensorGroundingState* state);

/* Ground one observation. On OK and DUPLICATE, *out_id (if given)
 * is the fact id. On rejection the store is untouched and the
 * matching counter increments. */
int sensor_grounding_ground(KnowledgeBase* kb, SensorGroundingState* state,
                            const SensorGroundingBinding* binding,
                            const Observation* observation,
                            uint32_t* out_id);

#endif
