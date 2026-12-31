#ifndef SEMANTIC_TX_OBSERVATION_H
#define SEMANTIC_TX_OBSERVATION_H

/*
 * semantic_tx_observation — first semantic typed-TX payload
 * contract, for exactly one producer/consumer pair:
 * sensors -> world_model.
 *
 * Typed stock TX telemetry (NodeBusStockTxReport) announces that
 * an exchange happened (type/size/sequence, no content). This
 * contract carries content: one conditioned sensor Observation
 * plus its caller-declared grounding binding (entity/predicate/
 * unit), published by the adopted "sensors" node on
 * SEMANTIC_TX_OBSERVATION_ID and consumed by the adopted
 * "world_model" node, whose handler validates the frame
 * fail-closed and grounds it as a PROPOSED world_model fact
 * (sensor_grounding discipline: basis NONE, no promote path).
 *
 * Contract: exact payload size, magic, major version must match
 * (minor is additive-optional and ignored), sequence nonzero and
 * strictly increasing per producer, reserved zero, observation
 * fields bounded (finite value, precision in [0,1],
 * measured_ms > 0, OBS_SENSOR modality, source matches the
 * binding sensor name), binding strings nonempty, NUL-terminated
 * and printable. Malformed, oversize, wrong-version, replayed,
 * or unbound frames are rejected and counted; the knowledge
 * store is untouched on rejection. Untagged legacy traffic and
 * telemetry reports are unchanged; no enforcement flip.
 *
 * Honest limits: one pair only; bindings are caller-declared,
 * not learned; facts are in-process in the bound knowledge base;
 * descriptors are in-process declarations, not authentication.
 */

#include <stddef.h>
#include <stdint.h>

#include "knowledge_base.h"
#include "observation.h"
#include "sensor_grounding.h"

/* Semantic partition: above the stock RX/TX partitions. Only
 * "sensors" declares it TX and only "world_model" declares it
 * RX in their generated descriptors (node_bus.c). */
#define SEMANTIC_TX_OBSERVATION_ID 0x12000u
#define SEMANTIC_TX_OBSERVATION_MAGIC 0x5354584fu /* "STXO" */
#define SEMANTIC_TX_OBSERVATION_MAJOR 1u
#define SEMANTIC_TX_OBSERVATION_MINOR 0u
#define SEMANTIC_TX_PRODUCER_NAME "sensors"
#define SEMANTIC_TX_CONSUMER_NAME "world_model"

typedef struct {
    uint32_t magic;         /* SEMANTIC_TX_OBSERVATION_MAGIC */
    uint16_t version_major; /* must equal MAJOR */
    uint16_t version_minor; /* additive-optional, ignored */
    uint64_t sequence;      /* per-producer, nonzero, increasing */
    Observation observation;
    char sensor_name[OBSERVATION_SOURCE_MAX]; /* binding name */
    char entity[KB_NAME_MAX];
    char predicate[KB_NAME_MAX];
    char unit[SENSOR_GROUNDING_UNIT_MAX]; /* may be empty */
    uint32_t reserved;                    /* must be 0 */
} SemanticTxObservationFrame;

typedef struct {
    uint64_t published;          /* producer frames queued */
    uint64_t publish_rejected;   /* invalid input / bus refusal */
    uint64_t consumed;           /* frames grounded PROPOSED */
    uint64_t duplicates;         /* grounded already; no new fact */
    uint64_t rejected_malformed; /* size/magic/fields/bounds */
    uint64_t rejected_version;   /* major version mismatch */
    uint64_t rejected_replay;    /* sequence not increasing */
    uint64_t rejected_unbound;   /* no knowledge base bound */
    uint64_t rejected_grounding; /* stale/conflict/full store */
} SemanticTxObservationCounters;

/* Bind the consumer's knowledge base (harness binds its store at
 * init) and reset counters, per-sensor grounding state, and the
 * producer/consumer sequence trackers. NULL unbinds: consumption
 * then fails closed and is counted. */
void semantic_tx_observation_reset(KnowledgeBase* kb);

/* Producer: validate and publish one frame from the adopted
 * "sensors" node. Returns 0 when queued on the bus, -1 on
 * invalid input or bus refusal (counted either way). Delivery
 * happens through the normal kernel poll / bus dispatch. */
int semantic_tx_observation_publish(
    const SensorGroundingBinding* binding,
    const Observation* observation);

/* Consumer entry for the world_model stock handler: payload is
 * one bus frame's data. Returns 0 when grounded (or an exact
 * duplicate), -1 on any rejection (counted, store untouched). */
int semantic_tx_observation_consume(const void* data, size_t size);

/* 1 when a payload claims this contract (exact size + magic),
 * so the consumer handler can route it here and let validation
 * reject it counted, instead of guessing at other payloads. */
int semantic_tx_observation_is_frame(const void* data, size_t size);

const SemanticTxObservationCounters*
semantic_tx_observation_counters(void);

#endif
