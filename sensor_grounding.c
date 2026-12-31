#include "sensor_grounding.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

static int valid_text(const char* s, size_t max) {
    if (!s || !s[0]) return 0;
    return strlen(s) < max;
}

/* Fixed-size wire text must be NUL-terminated within the field and
 * carry no nonzero bytes after the terminator (zero-padded, per
 * observation.h); anything else is malformed, never repaired. */
static int valid_wire_text(const char* s, size_t max) {
    size_t i = 0;
    while (i < max && s[i] != '\0') i++;
    if (i == 0 || i == max) return 0;
    for (size_t j = i + 1; j < max; j++)
        if (s[j] != '\0') return 0;
    return 1;
}

void sensor_grounding_state_init(SensorGroundingState* state) {
    if (!state) return;
    memset(state, 0, sizeof(*state));
}

static int reject(SensorGroundingState* state, int result) {
    if (state) {
        if (result == SENSOR_GROUNDING_ERR_STALE)
            state->counters.rejected_stale++;
        else if (result == SENSOR_GROUNDING_ERR_CONFLICT)
            state->counters.rejected_conflict++;
        else if (result == SENSOR_GROUNDING_ERR_INVALID)
            state->counters.rejected_invalid++;
    }
    return result;
}

int sensor_grounding_ground(KnowledgeBase* kb, SensorGroundingState* state,
                            const SensorGroundingBinding* binding,
                            const Observation* observation,
                            uint32_t* out_id) {
    if (!kb || !state || !binding || !observation)
        return reject(state, SENSOR_GROUNDING_ERR_INVALID);
    if (!valid_text(binding->sensor_name, OBSERVATION_SOURCE_MAX) ||
        !valid_text(binding->entity, KB_NAME_MAX) ||
        !valid_text(binding->predicate, KB_NAME_MAX) ||
        strlen(binding->unit) >= SENSOR_GROUNDING_UNIT_MAX)
        return reject(state, SENSOR_GROUNDING_ERR_INVALID);
    /* One state tracks one sensor stream. */
    if (state->sensor_name[0] &&
        strcmp(state->sensor_name, binding->sensor_name) != 0)
        return reject(state, SENSOR_GROUNDING_ERR_INVALID);

    if (observation->magic != OBSERVATION_MAGIC ||
        observation->modality != OBS_SENSOR ||
        !valid_wire_text(observation->source, OBSERVATION_SOURCE_MAX) ||
        strcmp(observation->source, binding->sensor_name) != 0 ||
        observation->sensor_id < 0 || observation->measured_ms <= 0 ||
        !isfinite(observation->value) ||
        !isfinite(observation->precision) ||
        observation->precision < 0.0f || observation->precision > 1.0f)
        return reject(state, SENSOR_GROUNDING_ERR_INVALID);

    /* Render the measured value exactly as the fact's object.
     * -0.0 is the same measurement as 0.0. */
    double value = (double)observation->value;
    if (value == 0.0) value = 0.0;
    char object[KB_NAME_MAX];
    int n = binding->unit[0]
                ? snprintf(object, sizeof(object), "%.6g %s", value,
                           binding->unit)
                : snprintf(object, sizeof(object), "%.6g", value);
    if (n < 0 || (size_t)n >= sizeof(object))
        return reject(state, SENSOR_GROUNDING_ERR_INVALID);

    char source[KB_NAME_MAX];
    n = snprintf(source, sizeof(source), "sensor:%s",
                 binding->sensor_name);
    if (n < 0 || (size_t)n >= sizeof(source))
        return reject(state, SENSOR_GROUNDING_ERR_INVALID);

    /* Exact triple already recorded (PROPOSED or ACCEPTED):
     * duplicate — report the existing fact, never a second copy
     * and never a downgrade of an accepted fact. Checked before
     * staleness so a replayed identical reading is a duplicate,
     * not stale evidence. */
    for (size_t i = 0; i < kb->fact_count; i++) {
        const KbFact* f = &kb->facts[i];
        if (f->status != KB_FACT_RETRACTED &&
            strcmp(f->subject, binding->entity) == 0 &&
            strcmp(f->predicate, binding->predicate) == 0 &&
            strcmp(f->object, object) == 0) {
            if (out_id) *out_id = f->id;
            state->counters.duplicates++;
            return SENSOR_GROUNDING_DUPLICATE;
        }
    }

    /* Sequenced streams ground in order; a replayed or overtaken
     * sequence carrying new content is stale evidence, counted
     * and dropped. */
    if (observation->seq != 0 && state->last_seq != 0 &&
        observation->seq <= state->last_seq)
        return reject(state, SENSOR_GROUNDING_ERR_STALE);

    /* Order/conflict discipline against what this sensor already
     * grounded for the same entity/predicate: an older instant is
     * stale; the same instant with a different value conflicts.
     * Retracted facts are history and block nothing. */
    for (size_t i = 0; i < kb->fact_count; i++) {
        const KbFact* f = &kb->facts[i];
        if (f->status == KB_FACT_RETRACTED) continue;
        if (strcmp(f->subject, binding->entity) != 0 ||
            strcmp(f->predicate, binding->predicate) != 0 ||
            strcmp(f->source, source) != 0)
            continue;
        if (f->valid_from > observation->measured_ms)
            return reject(state, SENSOR_GROUNDING_ERR_STALE);
        if (f->valid_from == observation->measured_ms &&
            strcmp(f->object, object) != 0)
            return reject(state, SENSOR_GROUNDING_ERR_CONFLICT);
    }

    uint32_t id = 0;
    int rc = kb_world_add_fact(kb, binding->entity, binding->predicate,
                               object, source,
                               (double)observation->precision, NULL,
                               observation->measured_ms,
                               observation->measured_ms, &id);
    if (rc == KB_ERR_DUPLICATE) {
        /* Same triple already recorded (PROPOSED or ACCEPTED):
         * report the existing fact, never a second copy and never
         * a downgrade of an accepted fact. */
        for (size_t i = 0; i < kb->fact_count; i++) {
            const KbFact* f = &kb->facts[i];
            if (f->status != KB_FACT_RETRACTED &&
                strcmp(f->subject, binding->entity) == 0 &&
                strcmp(f->predicate, binding->predicate) == 0 &&
                strcmp(f->object, object) == 0) {
                if (out_id) *out_id = f->id;
                break;
            }
        }
        state->counters.duplicates++;
        return SENSOR_GROUNDING_DUPLICATE;
    }
    if (rc == KB_ERR_FULL) return SENSOR_GROUNDING_ERR_FULL;
    if (rc != KB_OK)
        return reject(state, SENSOR_GROUNDING_ERR_INVALID);

    if (!state->sensor_name[0])
        memcpy(state->sensor_name, binding->sensor_name,
               strlen(binding->sensor_name) + 1);
    if (observation->seq != 0) state->last_seq = observation->seq;
    state->counters.grounded++;
    if (out_id) *out_id = id;
    return SENSOR_GROUNDING_OK;
}
