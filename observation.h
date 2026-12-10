#ifndef OBSERVATION_H
#define OBSERVATION_H

/*
 * observation.h — the typed observation contract (Milestone B).
 *
 * A sensor reading that cognition can consume without ever being
 * rendered as text: provenance (source + sensor id), measurement
 * time, raw value, and source-declared precision. The struct is
 * pointer-free and fits in one Message payload (MAX_MESSAGE_SIZE).
 * Payload convention and validation rules: docs/PROTOCOLS.md §10.
 *
 * There is deliberately no cognitive confidence in the observation:
 * confidence lives in hypotheses/relations (cognition's own
 * structures) and must never be confused with source precision.
 * precision 0.0 means "unmeasured", never "perfect".
 */

#include <stdint.h>
#include "port.h"

#define OBSERVATION_MAGIC UINT32_C(0x4F425356) /* "OBSV" */
#define OBSERVATION_SOURCE_MAX 32

typedef enum {
    OBS_SENSOR = 1
    /* 2.. reserved for future modalities (text utterance, vision,
       audio). A second modality adds a union member; it does not
       change this struct's existing fields. */
} ObservationModality;

typedef struct {
    uint32_t magic;               /* OBSERVATION_MAGIC */
    uint32_t seq;                 /* per-source monotonic, starting at 1; 0 = unsequenced */
    int64_t measured_ms;          /* clock_now_ms() at read time; 0 = unknown */
    char source[OBSERVATION_SOURCE_MAX]; /* sensor name, e.g. "port_queue_depth" */
    int32_t sensor_id;            /* Sensor.id (sensor.h) */
    ObservationModality modality; /* OBS_SENSOR */
    float value;                  /* raw measured value; must be finite */
    float precision;              /* source-declared precision; 0.0 = unmeasured */
} Observation;

_Static_assert(sizeof(Observation) <= MAX_MESSAGE_SIZE,
               "Observation must fit in one Message payload");

#endif
