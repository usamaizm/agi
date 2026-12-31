#ifndef SEMANTIC_TX_CONCLUSION_H
#define SEMANTIC_TX_CONCLUSION_H

/*
 * semantic_tx_conclusion — second semantic typed-TX payload
 * contract, for exactly one producer/consumer pair:
 * reasoning -> planning.
 *
 * The first pair (semantic_tx_observation) carries a conditioned
 * sensor observation sensors -> world_model. This contract
 * carries content the other way through cognition: one reasoning
 * consult outcome (subject/predicate/object, verified flag,
 * support/contradiction sums, premise assertion ids) published
 * by the adopted "reasoning" node on
 * SEMANTIC_TX_CONCLUSION_ID and consumed by the "planning" node,
 * which joins the bus plug-and-play (planning is a Tier-0
 * substrate, not one of the 64 adopted stock descriptors).
 *
 * Consumer semantics are honest about epistemics: a verified
 * conclusion is counted and creates nothing (planning does not
 * re-litigate settled knowledge); an unverified consult is a
 * measured knowledge gap, so planning creates one learning plan
 * for the subject ("Ask what <subject> means." steps from
 * planning_create) unless an active plan for that subject
 * already exists (counted duplicate). Nothing is accepted,
 * promoted, or written to any knowledge store by this contract;
 * a plan is a proposal to investigate, not a belief.
 *
 * Contract: exact payload size, magic, major version must match
 * (minor additive-optional, ignored), sequence nonzero and
 * strictly increasing per producer, reserved zero, fields
 * nonempty NUL-terminated printable, verified in {0,1},
 * support/contradiction finite in [0,64], premise_count <= 8
 * with nonzero premise ids below it and zero above it.
 * Malformed, wrong-version, replayed, or unbound frames are
 * rejected and counted; planning state is untouched on
 * rejection and a rejected frame does not burn its sequence.
 *
 * The consumer's planning operations are bound by the harness
 * (create-plan and active-plan-exists callbacks), so this
 * substrate links no planning code directly; unbound consumption
 * fails closed and is counted.
 *
 * Honest limits: one pair only; the plan target is the consult
 * subject verbatim (bounded to planning's 48-byte target, and
 * predicate/object to 32/48 bytes so the frame fits the bus
 * payload bound; longer fields reject counted at publish);
 * descriptors are in-process declarations, not authentication;
 * no enforcement flip, untagged legacy traffic unchanged.
 */

#include <stddef.h>
#include <stdint.h>

#define SEMANTIC_TX_CONCLUSION_ID 0x12001u
#define SEMANTIC_TX_CONCLUSION_MAGIC 0x53545843u /* "STXC" */
#define SEMANTIC_TX_CONCLUSION_MAJOR 1u
#define SEMANTIC_TX_CONCLUSION_MINOR 0u
#define SEMANTIC_TX_CONCLUSION_PRODUCER_NAME "reasoning"
#define SEMANTIC_TX_CONCLUSION_CONSUMER_NAME "planning"
#define SEMANTIC_TX_CONCLUSION_SUBJECT_MAX 48
#define SEMANTIC_TX_CONCLUSION_PREDICATE_MAX 32
#define SEMANTIC_TX_CONCLUSION_OBJECT_MAX 48
#define SEMANTIC_TX_CONCLUSION_MAX_PREMISES 8

typedef struct {
    uint32_t magic;         /* SEMANTIC_TX_CONCLUSION_MAGIC */
    uint16_t version_major; /* must equal MAJOR */
    uint16_t version_minor; /* additive-optional, ignored */
    uint64_t sequence;      /* per-producer, nonzero, increasing */
    char subject[SEMANTIC_TX_CONCLUSION_SUBJECT_MAX];
    char predicate[SEMANTIC_TX_CONCLUSION_PREDICATE_MAX];
    char object[SEMANTIC_TX_CONCLUSION_OBJECT_MAX];
    uint32_t verified;      /* 0 or 1 */
    float support;          /* finite, [0,64] */
    float contradiction;    /* finite, [0,64] */
    uint32_t premise_count; /* <= MAX_PREMISES */
    uint64_t premise_ids[SEMANTIC_TX_CONCLUSION_MAX_PREMISES];
    uint32_t reserved;      /* must be 0 */
} SemanticTxConclusionFrame;

typedef struct {
    uint64_t published;          /* producer frames queued */
    uint64_t publish_rejected;   /* invalid input / bus refusal */
    uint64_t consumed_verified;  /* verified; no plan created */
    uint64_t plans_created;      /* unverified gap -> new plan */
    uint64_t duplicates;         /* active plan already exists */
    uint64_t rejected_malformed; /* size/magic/fields/bounds */
    uint64_t rejected_version;   /* major version mismatch */
    uint64_t rejected_replay;    /* sequence not increasing */
    uint64_t rejected_unbound;   /* no planning ops bound */
    uint64_t rejected_planning;  /* plan creation refused/full */
} SemanticTxConclusionCounters;

/* Consumer planning operations, bound by the harness.
 * create_plan returns a plan index >= 0 or -1 (planning_create);
 * active_plan_exists returns 1 when an active plan for the
 * target already exists. */
typedef int (*SemanticTxCreatePlanFn)(const char* target);
typedef int (*SemanticTxPlanExistsFn)(const char* target);

/* Bind consumer operations and reset counters and the
 * producer/consumer sequence trackers. NULL callbacks unbind:
 * consumption then fails closed and is counted. */
void semantic_tx_conclusion_reset(SemanticTxCreatePlanFn create_plan,
                                  SemanticTxPlanExistsFn plan_exists);

/* Producer: validate and publish one consult outcome from the
 * adopted "reasoning" node. premise_ids may be NULL only when
 * premise_count is 0. Returns 0 when queued, -1 on invalid
 * input or bus refusal (counted either way). */
int semantic_tx_conclusion_publish(const char* subject,
                                   const char* predicate,
                                   const char* object, int verified,
                                   float support, float contradiction,
                                   const uint64_t* premise_ids,
                                   uint32_t premise_count);

/* Consumer entry for the planning node handler. Returns 0 when
 * acted on (verified counted, plan created, or duplicate),
 * -1 on any rejection (counted, planning untouched). */
int semantic_tx_conclusion_consume(const void* data, size_t size);

/* 1 when a payload claims this contract (exact size + magic). */
int semantic_tx_conclusion_is_frame(const void* data, size_t size);

const SemanticTxConclusionCounters*
semantic_tx_conclusion_counters(void);

#endif
