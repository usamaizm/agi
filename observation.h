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
    OBS_SENSOR = 1,
    OBS_TEXT = 2 /* text utterance; payload is TextObservation below */
    /* 3.. reserved for future modalities (vision, audio). */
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

/* Typed text utterance (io -> cognition route): one interactive
 * input line as a first-class observation, so the REPL perceives
 * through the message path instead of calling cognition directly.
 * Distinguished from the sensor Observation by exact payload size
 * and modality; the sensor struct above is unchanged. The handler
 * authenticates the producer port ("io"), never the source string
 * alone, and dedups by seq so a line is perceived exactly once.
 * Lines longer than TEXT_OBSERVATION_TEXT_MAX - 1 are not truncated
 * into a different utterance: the producer refuses them and the
 * caller falls back to direct handling, loudly. */
#define TEXT_OBSERVATION_TEXT_MAX 200

typedef struct {
    uint32_t magic;               /* OBSERVATION_MAGIC */
    uint32_t seq;                 /* per-producer monotonic, starting at 1 */
    int64_t measured_ms;          /* clock_now_ms() at read time; must be > 0 */
    char source[OBSERVATION_SOURCE_MAX]; /* exactly "io", zero-padded */
    ObservationModality modality; /* OBS_TEXT */
    uint16_t text_len;            /* strlen(text); 1..TEXT_OBSERVATION_TEXT_MAX-1 */
    uint16_t reserved;            /* must be 0 */
    char text[TEXT_OBSERVATION_TEXT_MAX]; /* NUL-terminated, zero-padded */
} TextObservation;

_Static_assert(sizeof(TextObservation) <= MAX_MESSAGE_SIZE,
               "TextObservation must fit in one Message payload");

#endif
