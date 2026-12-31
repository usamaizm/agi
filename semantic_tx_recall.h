#ifndef SEMANTIC_TX_RECALL_H
#define SEMANTIC_TX_RECALL_H

/*
 * semantic_tx_recall — third semantic typed-TX payload
 * contract, for exactly one producer/consumer pair:
 * memory -> reasoning.
 *
 * The first pair (semantic_tx_observation) carries a conditioned
 * sensor observation sensors -> world_model; the second
 * (semantic_tx_conclusion) carries a reasoning consult outcome
 * reasoning -> planning. This contract carries one recalled
 * verbatim memory item (content, short/long-term kind,
 * importance, cycle timestamp, access count, and the canonical
 * assertion id it cites, -1 = none) published by the adopted
 * "memory" node on SEMANTIC_TX_RECALL_ID and consumed by the
 * adopted "reasoning" node. Both are among the 64 adopted
 * stock descriptors; no plug-and-play join is needed.
 *
 * Consumer semantics are honest about epistemics: a recalled
 * item is a record that something was stored, not evidence
 * that it is true. Reasoning therefore records the content as
 * an UNVERIFIED hypothesis at neutral confidence 0.5 (the
 * consult precedent) — importance is carried for audit and is
 * explicitly NOT used as confidence, and a cited assertion id
 * is provenance, not verification. Nothing is verified,
 * accepted, promoted, or written to any knowledge store. A
 * recall whose content already stands as a hypothesis is a
 * counted duplicate and creates nothing.
 *
 * Contract: exact payload size, magic, major version must
 * match (minor additive-optional, ignored), sequence nonzero
 * and strictly increasing per producer, reserved zero, content
 * nonempty NUL-terminated printable and bounded to reasoning's
 * 64-byte claim field, kind in {STM, LTM}, importance finite
 * in [0,1], access_count >= 0, source_assertion_id is -1 or
 * > 0. Malformed, wrong-version, replayed, or unbound frames
 * are rejected and counted; reasoning state is untouched on
 * rejection and a rejected frame does not burn its sequence.
 *
 * The consumer's reasoning operations are bound by the harness
 * (record-hypothesis and hypothesis-exists callbacks), so this
 * substrate links no reasoning code directly; unbound
 * consumption fails closed and is counted.
 *
 * Honest limits: one pair only; memory content longer than
 * the 64-byte claim bound rejects counted at publish (the
 * recall itself still answers); descriptors are in-process
 * declarations, not authentication; no enforcement flip,
 * untagged legacy traffic unchanged.
 */

#include <stddef.h>
#include <stdint.h>

#define SEMANTIC_TX_RECALL_ID 0x12002u
#define SEMANTIC_TX_RECALL_MAGIC 0x53545852u /* "STXR" */
#define SEMANTIC_TX_RECALL_MAJOR 1u
#define SEMANTIC_TX_RECALL_MINOR 0u
#define SEMANTIC_TX_RECALL_PRODUCER_NAME "memory"
#define SEMANTIC_TX_RECALL_CONSUMER_NAME "reasoning"
#define SEMANTIC_TX_RECALL_CONTENT_MAX 64
#define SEMANTIC_TX_RECALL_KIND_STM 0u
#define SEMANTIC_TX_RECALL_KIND_LTM 1u

typedef struct {
    uint32_t magic;         /* SEMANTIC_TX_RECALL_MAGIC */
    uint16_t version_major; /* must equal MAJOR */
    uint16_t version_minor; /* additive-optional, ignored */
    uint64_t sequence;      /* per-producer, nonzero, increasing */
    char content[SEMANTIC_TX_RECALL_CONTENT_MAX];
    uint32_t kind;              /* KIND_STM or KIND_LTM */
    float importance;           /* finite, [0,1]; audit only */
    uint32_t timestamp;         /* memory cycle stamp */
    int32_t access_count;       /* >= 0, after this recall */
    int64_t source_assertion_id; /* cited assertion, -1 = none */
    uint32_t reserved;          /* must be 0 */
} SemanticTxRecallFrame;

typedef struct {
    uint64_t published;          /* producer frames queued */
    uint64_t publish_rejected;   /* invalid input / bus refusal */
    uint64_t hypotheses_created; /* recall -> unverified hyp. */
    uint64_t duplicates;         /* hypothesis already stands */
    uint64_t rejected_malformed; /* size/magic/fields/bounds */
    uint64_t rejected_version;   /* major version mismatch */
    uint64_t rejected_replay;    /* sequence not increasing */
    uint64_t rejected_unbound;   /* no reasoning ops bound */
    uint64_t rejected_reasoning; /* hypothesis record refused */
} SemanticTxRecallCounters;

/* Consumer reasoning operations, bound by the harness.
 * record_hypothesis records an unverified hypothesis at
 * neutral confidence and returns its index >= 0 or -1;
 * hypothesis_exists returns 1 when a hypothesis with exactly
 * this claim already stands. */
typedef int (*SemanticTxRecordHypothesisFn)(const char* claim);
typedef int (*SemanticTxHypothesisExistsFn)(const char* claim);

/* Bind consumer operations and reset counters and the
 * producer/consumer sequence trackers. NULL callbacks unbind:
 * consumption then fails closed and is counted. */
void semantic_tx_recall_reset(
    SemanticTxRecordHypothesisFn record_hypothesis,
    SemanticTxHypothesisExistsFn hypothesis_exists);

/* Producer: validate and publish one recalled item from the
 * adopted "memory" node. Returns 0 when queued, -1 on invalid
 * input or bus refusal (counted either way). */
int semantic_tx_recall_publish(const char* content, uint32_t kind,
                               float importance,
                               uint32_t timestamp,
                               int32_t access_count,
                               int64_t source_assertion_id);

/* Consumer entry for the reasoning stock handler wrapper.
 * Returns 0 when acted on (hypothesis created or duplicate),
 * -1 on any rejection (counted, reasoning untouched). */
int semantic_tx_recall_consume(const void* data, size_t size);

/* 1 when a payload claims this contract (exact size + magic). */
int semantic_tx_recall_is_frame(const void* data, size_t size);

const SemanticTxRecallCounters* semantic_tx_recall_counters(void);

#endif
