#include "semantic_tx_recall.h"

#include <math.h>
#include <string.h>

#include "node_bus.h"

static SemanticTxRecordHypothesisFn bound_record_hypothesis;
static SemanticTxHypothesisExistsFn bound_hypothesis_exists;
static SemanticTxRecallCounters counters;
static uint64_t next_sequence; /* producer, last issued */
static uint64_t last_consumed; /* consumer, last acted on */

void semantic_tx_recall_reset(
    SemanticTxRecordHypothesisFn record_hypothesis,
    SemanticTxHypothesisExistsFn hypothesis_exists) {
    bound_record_hypothesis = record_hypothesis;
    bound_hypothesis_exists = hypothesis_exists;
    memset(&counters, 0, sizeof(counters));
    next_sequence = 0;
    last_consumed = 0;
}

/* Nonempty, NUL-terminated within bound, printable ASCII only:
 * content becomes a hypothesis claim and printed provenance,
 * so control bytes or an unterminated field reject the frame.
 * Padding after the NUL must be zero, so a frame cannot smuggle
 * a second string past the claim bound. */
static int valid_content(const char* text, size_t bound) {
    size_t length = 0;
    if (!text) return 0;
    while (length < bound && text[length] != '\0') {
        unsigned char c = (unsigned char)text[length];
        if (c < 0x20u || c > 0x7eu) return 0;
        length++;
    }
    if (length == bound) return 0; /* unterminated */
    if (length == 0) return 0;
    for (size_t i = length + 1; i < bound; i++) {
        if (text[i] != '\0') return 0;
    }
    return 1;
}

static int valid_fields(uint32_t kind, float importance,
                        int32_t access_count,
                        int64_t source_assertion_id) {
    return (kind == SEMANTIC_TX_RECALL_KIND_STM ||
            kind == SEMANTIC_TX_RECALL_KIND_LTM) &&
           isfinite(importance) && importance >= 0.0f &&
           importance <= 1.0f && access_count >= 0 &&
           (source_assertion_id == -1 || source_assertion_id > 0);
}

int semantic_tx_recall_publish(const char* content, uint32_t kind,
                               float importance,
                               uint32_t timestamp,
                               int32_t access_count,
                               int64_t source_assertion_id) {
    /* Producer input is a C string, so validate it as one:
     * nonempty, printable, and short enough to NUL-terminate
     * inside the frame's claim bound. */
    size_t length = content ? strlen(content) : 0;
    int content_ok = length > 0 &&
                     length < SEMANTIC_TX_RECALL_CONTENT_MAX;
    if (content_ok) {
        for (size_t i = 0; i < length; i++) {
            unsigned char c = (unsigned char)content[i];
            if (c < 0x20u || c > 0x7eu) content_ok = 0;
        }
    }
    if (!content_ok ||
        !valid_fields(kind, importance, access_count,
                      source_assertion_id)) {
        counters.publish_rejected++;
        return -1;
    }
    SemanticTxRecallFrame frame;
    memset(&frame, 0, sizeof(frame));
    frame.magic = SEMANTIC_TX_RECALL_MAGIC;
    frame.version_major = SEMANTIC_TX_RECALL_MAJOR;
    frame.version_minor = SEMANTIC_TX_RECALL_MINOR;
    frame.sequence = next_sequence + 1;
    memcpy(frame.content, content, length + 1);
    frame.kind = kind;
    frame.importance = importance;
    frame.timestamp = timestamp;
    frame.access_count = access_count;
    frame.source_assertion_id = source_assertion_id;
    if (node_bus_publish(SEMANTIC_TX_RECALL_PRODUCER_NAME,
                         SEMANTIC_TX_RECALL_ID, &frame,
                         sizeof(frame)) != NODE_BUS_OK) {
        counters.publish_rejected++;
        return -1;
    }
    next_sequence = frame.sequence;
    counters.published++;
    return 0;
}

int semantic_tx_recall_is_frame(const void* data, size_t size) {
    if (!data || size != sizeof(SemanticTxRecallFrame)) {
        return 0;
    }
    uint32_t magic = 0;
    memcpy(&magic, data, sizeof(magic));
    return magic == SEMANTIC_TX_RECALL_MAGIC;
}

int semantic_tx_recall_consume(const void* data, size_t size) {
    if (!data || size != sizeof(SemanticTxRecallFrame)) {
        counters.rejected_malformed++;
        return -1;
    }
    SemanticTxRecallFrame frame;
    memcpy(&frame, data, sizeof(frame));
    if (frame.magic != SEMANTIC_TX_RECALL_MAGIC ||
        frame.reserved != 0 || frame.sequence == 0 ||
        !valid_content(frame.content,
                       SEMANTIC_TX_RECALL_CONTENT_MAX) ||
        !valid_fields(frame.kind, frame.importance,
                      frame.access_count,
                      frame.source_assertion_id)) {
        counters.rejected_malformed++;
        return -1;
    }
    if (frame.version_major != SEMANTIC_TX_RECALL_MAJOR) {
        counters.rejected_version++;
        return -1;
    }
    if (frame.sequence <= last_consumed) {
        counters.rejected_replay++;
        return -1;
    }
    if (!bound_record_hypothesis || !bound_hypothesis_exists) {
        counters.rejected_unbound++;
        return -1;
    }
    if (bound_hypothesis_exists(frame.content)) {
        counters.duplicates++;
    } else if (bound_record_hypothesis(frame.content) >= 0) {
        counters.hypotheses_created++;
    } else {
        counters.rejected_reasoning++;
        return -1;
    }
    /* Advance only on an acted-on frame: a rejected frame never
     * burns its sequence, a replay of an acted-on frame is
     * refused above. */
    last_consumed = frame.sequence;
    return 0;
}

const SemanticTxRecallCounters* semantic_tx_recall_counters(void) {
    return &counters;
}
