#include "semantic_tx_observation.h"

#include <math.h>
#include <string.h>

#include "node_bus.h"

#define SEMANTIC_TX_MAX_SENSORS 8

static KnowledgeBase* bound_kb;
static SemanticTxObservationCounters counters;
static uint64_t next_sequence;    /* producer, last issued */
static uint64_t last_consumed;    /* consumer, last accepted */
static SensorGroundingState grounding[SEMANTIC_TX_MAX_SENSORS];
static size_t grounding_count;

void semantic_tx_observation_reset(KnowledgeBase* kb) {
    bound_kb = kb;
    memset(&counters, 0, sizeof(counters));
    memset(grounding, 0, sizeof(grounding));
    grounding_count = 0;
    next_sequence = 0;
    last_consumed = 0;
}

/* Nonempty (unless allow_empty), NUL-terminated within bound,
 * printable ASCII only: binding strings become fact fields, so
 * control bytes or an unterminated field reject the frame. */
static int valid_field(const char* text, size_t bound,
                       int allow_empty) {
    size_t length = 0;
    while (length < bound && text[length] != '\0') {
        unsigned char c = (unsigned char)text[length];
        if (c < 0x20u || c > 0x7eu) return 0;
        length++;
    }
    if (length == bound) return 0; /* unterminated */
    return allow_empty || length > 0;
}

static int valid_observation(const Observation* obs,
                             const char* sensor_name) {
    if (obs->magic != OBSERVATION_MAGIC) return 0;
    if (obs->modality != OBS_SENSOR) return 0;
    if (obs->measured_ms <= 0) return 0;
    if (!isfinite(obs->value)) return 0;
    if (!isfinite(obs->precision) || obs->precision < 0.0f ||
        obs->precision > 1.0f) {
        return 0;
    }
    if (!valid_field(obs->source, OBSERVATION_SOURCE_MAX, 0)) {
        return 0;
    }
    /* The frame's declared binding must name the measured
     * sensor exactly; a relabelled reading never grounds. */
    return strcmp(obs->source, sensor_name) == 0;
}

static int valid_binding_fields(const char* entity,
                                const char* predicate,
                                const char* unit) {
    return valid_field(entity, KB_NAME_MAX, 0) &&
           valid_field(predicate, KB_NAME_MAX, 0) &&
           valid_field(unit, SENSOR_GROUNDING_UNIT_MAX, 1);
}

int semantic_tx_observation_publish(
    const SensorGroundingBinding* binding,
    const Observation* observation) {
    if (!binding || !observation ||
        !valid_field(binding->sensor_name,
                     OBSERVATION_SOURCE_MAX, 0) ||
        !valid_binding_fields(binding->entity, binding->predicate,
                              binding->unit) ||
        !valid_observation(observation, binding->sensor_name)) {
        counters.publish_rejected++;
        return -1;
    }
    SemanticTxObservationFrame frame;
    memset(&frame, 0, sizeof(frame));
    frame.magic = SEMANTIC_TX_OBSERVATION_MAGIC;
    frame.version_major = SEMANTIC_TX_OBSERVATION_MAJOR;
    frame.version_minor = SEMANTIC_TX_OBSERVATION_MINOR;
    frame.sequence = next_sequence + 1;
    frame.observation = *observation;
    memcpy(frame.sensor_name, binding->sensor_name,
           sizeof(frame.sensor_name));
    memcpy(frame.entity, binding->entity, sizeof(frame.entity));
    memcpy(frame.predicate, binding->predicate,
           sizeof(frame.predicate));
    memcpy(frame.unit, binding->unit, sizeof(frame.unit));
    if (node_bus_publish(SEMANTIC_TX_PRODUCER_NAME,
                         SEMANTIC_TX_OBSERVATION_ID, &frame,
                         sizeof(frame)) != NODE_BUS_OK) {
        counters.publish_rejected++;
        return -1;
    }
    next_sequence = frame.sequence;
    counters.published++;
    return 0;
}

int semantic_tx_observation_is_frame(const void* data, size_t size) {
    if (!data || size != sizeof(SemanticTxObservationFrame)) {
        return 0;
    }
    uint32_t magic = 0;
    memcpy(&magic, data, sizeof(magic));
    return magic == SEMANTIC_TX_OBSERVATION_MAGIC;
}

static SensorGroundingState* grounding_for(const char* sensor) {
    for (size_t i = 0; i < grounding_count; i++) {
        if (strcmp(grounding[i].sensor_name, sensor) == 0) {
            return &grounding[i];
        }
    }
    if (grounding_count >= SEMANTIC_TX_MAX_SENSORS) return NULL;
    SensorGroundingState* state = &grounding[grounding_count++];
    sensor_grounding_state_init(state);
    memcpy(state->sensor_name, sensor, strlen(sensor) + 1);
    return state;
}

int semantic_tx_observation_consume(const void* data, size_t size) {
    if (!data || size != sizeof(SemanticTxObservationFrame)) {
        counters.rejected_malformed++;
        return -1;
    }
    SemanticTxObservationFrame frame;
    memcpy(&frame, data, sizeof(frame));
    if (frame.magic != SEMANTIC_TX_OBSERVATION_MAGIC ||
        frame.reserved != 0 || frame.sequence == 0 ||
        !valid_binding_fields(frame.entity, frame.predicate,
                              frame.unit) ||
        !valid_field(frame.sensor_name,
                     OBSERVATION_SOURCE_MAX, 0) ||
        !valid_observation(&frame.observation,
                           frame.sensor_name)) {
        counters.rejected_malformed++;
        return -1;
    }
    if (frame.version_major != SEMANTIC_TX_OBSERVATION_MAJOR) {
        counters.rejected_version++;
        return -1;
    }
    if (frame.sequence <= last_consumed) {
        counters.rejected_replay++;
        return -1;
    }
    if (!bound_kb) {
        counters.rejected_unbound++;
        return -1;
    }
    SensorGroundingBinding binding;
    memset(&binding, 0, sizeof(binding));
    memcpy(binding.sensor_name, frame.sensor_name,
           sizeof(binding.sensor_name));
    memcpy(binding.entity, frame.entity, sizeof(binding.entity));
    memcpy(binding.predicate, frame.predicate,
           sizeof(binding.predicate));
    memcpy(binding.unit, frame.unit, sizeof(binding.unit));
    SensorGroundingState* state =
        grounding_for(binding.sensor_name);
    if (!state) {
        counters.rejected_grounding++;
        return -1;
    }
    uint32_t fact_id = 0;
    int result = sensor_grounding_ground(bound_kb, state, &binding,
                                         &frame.observation,
                                         &fact_id);
    if (result == SENSOR_GROUNDING_OK) {
        counters.consumed++;
    } else if (result == SENSOR_GROUNDING_DUPLICATE) {
        counters.duplicates++;
    } else {
        counters.rejected_grounding++;
        return -1;
    }
    /* Advance only on an acted-on frame, so a rejected frame
     * never burns its sequence for a corrected retransmission
     * with a higher one, and a replay of an acted-on frame is
     * refused above. */
    last_consumed = frame.sequence;
    return 0;
}

const SemanticTxObservationCounters*
semantic_tx_observation_counters(void) {
    return &counters;
}
