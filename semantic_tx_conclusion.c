#include "semantic_tx_conclusion.h"

#include <math.h>
#include <string.h>

#include "node_bus.h"

static SemanticTxCreatePlanFn bound_create_plan;
static SemanticTxPlanExistsFn bound_plan_exists;
static SemanticTxConclusionCounters counters;
static uint64_t next_sequence; /* producer, last issued */
static uint64_t last_consumed; /* consumer, last acted on */

void semantic_tx_conclusion_reset(SemanticTxCreatePlanFn create_plan,
                                  SemanticTxPlanExistsFn plan_exists) {
    bound_create_plan = create_plan;
    bound_plan_exists = plan_exists;
    memset(&counters, 0, sizeof(counters));
    next_sequence = 0;
    last_consumed = 0;
}

/* Nonempty, NUL-terminated within bound, printable ASCII only:
 * fields become a plan target and printed provenance, so
 * control bytes or an unterminated field reject the frame. */
static int valid_field(const char* text, size_t bound) {
    size_t length = 0;
    if (!text) return 0;
    while (length < bound && text[length] != '\0') {
        unsigned char c = (unsigned char)text[length];
        if (c < 0x20u || c > 0x7eu) return 0;
        length++;
    }
    if (length == bound) return 0; /* unterminated */
    return length > 0;
}

static int valid_sums(float support, float contradiction) {
    return isfinite(support) && support >= 0.0f &&
           support <= 64.0f && isfinite(contradiction) &&
           contradiction >= 0.0f && contradiction <= 64.0f;
}

static int valid_premises(const uint64_t* ids, uint32_t count) {
    if (count > SEMANTIC_TX_CONCLUSION_MAX_PREMISES) return 0;
    if (count > 0 && !ids) return 0;
    for (uint32_t i = 0; i < count; i++) {
        if (ids[i] == 0) return 0;
    }
    return 1;
}

int semantic_tx_conclusion_publish(const char* subject,
                                   const char* predicate,
                                   const char* object, int verified,
                                   float support, float contradiction,
                                   const uint64_t* premise_ids,
                                   uint32_t premise_count) {
    if (!valid_field(subject, SEMANTIC_TX_CONCLUSION_SUBJECT_MAX) ||
        !valid_field(predicate, SEMANTIC_TX_CONCLUSION_PREDICATE_MAX) ||
        !valid_field(object, SEMANTIC_TX_CONCLUSION_OBJECT_MAX) ||
        (verified != 0 && verified != 1) ||
        !valid_sums(support, contradiction) ||
        !valid_premises(premise_ids, premise_count)) {
        counters.publish_rejected++;
        return -1;
    }
    SemanticTxConclusionFrame frame;
    memset(&frame, 0, sizeof(frame));
    frame.magic = SEMANTIC_TX_CONCLUSION_MAGIC;
    frame.version_major = SEMANTIC_TX_CONCLUSION_MAJOR;
    frame.version_minor = SEMANTIC_TX_CONCLUSION_MINOR;
    frame.sequence = next_sequence + 1;
    memcpy(frame.subject, subject, strlen(subject) + 1);
    memcpy(frame.predicate, predicate, strlen(predicate) + 1);
    memcpy(frame.object, object, strlen(object) + 1);
    frame.verified = (uint32_t)verified;
    frame.support = support;
    frame.contradiction = contradiction;
    frame.premise_count = premise_count;
    for (uint32_t i = 0; i < premise_count; i++) {
        frame.premise_ids[i] = premise_ids[i];
    }
    if (node_bus_publish(SEMANTIC_TX_CONCLUSION_PRODUCER_NAME,
                         SEMANTIC_TX_CONCLUSION_ID, &frame,
                         sizeof(frame)) != NODE_BUS_OK) {
        counters.publish_rejected++;
        return -1;
    }
    next_sequence = frame.sequence;
    counters.published++;
    return 0;
}

int semantic_tx_conclusion_is_frame(const void* data, size_t size) {
    if (!data || size != sizeof(SemanticTxConclusionFrame)) {
        return 0;
    }
    uint32_t magic = 0;
    memcpy(&magic, data, sizeof(magic));
    return magic == SEMANTIC_TX_CONCLUSION_MAGIC;
}

int semantic_tx_conclusion_consume(const void* data, size_t size) {
    if (!data || size != sizeof(SemanticTxConclusionFrame)) {
        counters.rejected_malformed++;
        return -1;
    }
    SemanticTxConclusionFrame frame;
    memcpy(&frame, data, sizeof(frame));
    int premises_ok =
        frame.premise_count <= SEMANTIC_TX_CONCLUSION_MAX_PREMISES;
    if (premises_ok) {
        for (uint32_t i = 0;
             i < SEMANTIC_TX_CONCLUSION_MAX_PREMISES; i++) {
            if (i < frame.premise_count &&
                frame.premise_ids[i] == 0) {
                premises_ok = 0;
            }
            if (i >= frame.premise_count &&
                frame.premise_ids[i] != 0) {
                premises_ok = 0;
            }
        }
    }
    if (frame.magic != SEMANTIC_TX_CONCLUSION_MAGIC ||
        frame.reserved != 0 || frame.sequence == 0 ||
        !valid_field(frame.subject,
                     SEMANTIC_TX_CONCLUSION_SUBJECT_MAX) ||
        !valid_field(frame.predicate,
                     SEMANTIC_TX_CONCLUSION_PREDICATE_MAX) ||
        !valid_field(frame.object,
                     SEMANTIC_TX_CONCLUSION_OBJECT_MAX) ||
        frame.verified > 1 ||
        !valid_sums(frame.support, frame.contradiction) ||
        !premises_ok) {
        counters.rejected_malformed++;
        return -1;
    }
    if (frame.version_major != SEMANTIC_TX_CONCLUSION_MAJOR) {
        counters.rejected_version++;
        return -1;
    }
    if (frame.sequence <= last_consumed) {
        counters.rejected_replay++;
        return -1;
    }
    if (!bound_create_plan || !bound_plan_exists) {
        counters.rejected_unbound++;
        return -1;
    }
    if (frame.verified) {
        /* Settled knowledge needs no learning plan; counted so
         * the exchange is observed, nothing created. */
        counters.consumed_verified++;
    } else if (bound_plan_exists(frame.subject)) {
        counters.duplicates++;
    } else if (bound_create_plan(frame.subject) >= 0) {
        counters.plans_created++;
    } else {
        counters.rejected_planning++;
        return -1;
    }
    /* Advance only on an acted-on frame: a rejected frame never
     * burns its sequence, a replay of an acted-on frame is
     * refused above. */
    last_consumed = frame.sequence;
    return 0;
}

const SemanticTxConclusionCounters*
semantic_tx_conclusion_counters(void) {
    return &counters;
}
