/* Dummy-handler tranche 2: memory-cluster handlers (memory,
 * recall, consolidation, semantic_memory, snapshot, snapshots).
 * Pins each handler's contract: accepted signal mutates exactly
 * the documented state; unknown type, malformed payload, duplicate
 * id, and full-table cases are rejected (-1) with state untouched
 * — fail-closed, never absorbed. Nothing here accepts knowledge:
 * semantic_memory writes canonical PROPOSED assertions only. */

#include "memory.h"
#include "recall.h"
#include "consolidation.h"
#include "semantic_memory.h"
#include "snapshot.h"
#include "snapshots.h"
#include "knowledge_graph.h"
#include "port.h"

#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

static Message text_msg(MessageType type, const char* text) {
    Message msg;
    memset(&msg, 0, sizeof(msg));
    msg.type = type;
    msg.from_port = -1;
    msg.size = strlen(text) + 1;
    memcpy(msg.data, text, msg.size);
    return msg;
}

static Message binary_msg(MessageType type, const void* payload,
                          size_t size) {
    Message msg;
    memset(&msg, 0, sizeof(msg));
    msg.type = type;
    msg.from_port = -1;
    msg.size = size;
    memcpy(msg.data, payload, size);
    return msg;
}

int main(void) {
    /* memory: MSG_NOTIFY text stores short-term; rest rejected. */
    memory_init(memory_module_state());
    Message m = text_msg(MSG_NOTIFY, "the kettle is on");
    assert(memory_handle_message(&m) == 0);
    assert(memory_module_state()->stm_count == 1);
    MemoryItem* item = memory_retrieve(memory_module_state(), "kettle");
    assert(item != NULL);
    assert(item->type == MEMORY_STM);
    assert(fabsf(item->importance - 0.5f) < 0.001f);
    /* Identical re-store updates in place, no second item. */
    assert(memory_handle_message(&m) == 0);
    assert(memory_module_state()->stm_count == 1);
    m = text_msg(MSG_REQUEST, "another record");
    assert(memory_handle_message(&m) == -1);
    assert(memory_module_state()->stm_count == 1);
    m = text_msg(MSG_NOTIFY, "unterminated");
    m.data[m.size - 1] = 'x';
    assert(memory_handle_message(&m) == -1);
    assert(memory_module_state()->stm_count == 1);
    m = text_msg(MSG_NOTIFY, "");
    assert(memory_handle_message(&m) == -1);
    assert(memory_handle_message(NULL) == -1);
    /* Full store rejects a new record instead of dropping it. */
    for (int i = memory_module_state()->stm_count; i < MAX_MEMORIES; i++) {
        char filler[32];
        snprintf(filler, sizeof(filler), "filler-%d", i);
        assert(memory_store(memory_module_state(), filler,
                            MEMORY_STM, 0.5f));
    }
    m = text_msg(MSG_NOTIFY, "one too many");
    assert(memory_handle_message(&m) == -1);
    assert(memory_module_state()->stm_count == MAX_MEMORIES);

    /* recall: exact reported outcomes only. */
    recall_init(recall_module_state());
    m = text_msg(MSG_NOTIFY, "success");
    assert(recall_handle_message(&m) == 0);
    assert(recall_module_state()->memory_count == 1);
    assert(recall_module_state()->recall_accuracy > 0.0f);
    float accuracy = recall_module_state()->recall_accuracy;
    m = text_msg(MSG_NOTIFY, "failure");
    assert(recall_handle_message(&m) == 0);
    assert(recall_module_state()->memory_count == 2);
    assert(recall_module_state()->recall_accuracy < accuracy);
    m = text_msg(MSG_NOTIFY, "maybe");
    assert(recall_handle_message(&m) == -1);
    assert(recall_module_state()->memory_count == 2);
    m = text_msg(MSG_REQUEST, "success");
    assert(recall_handle_message(&m) == -1);
    assert(recall_module_state()->memory_count == 2);

    /* consolidation: exact "event" counts; never triggers a run. */
    consolidation_init(consolidation_module_state());
    m = text_msg(MSG_NOTIFY, "event");
    assert(consolidation_handle_message(&m) == 0);
    assert(consolidation_handle_message(&m) == 0);
    assert(consolidation_module_state()->events_since_last == 2);
    m = text_msg(MSG_NOTIFY, "consolidate");
    assert(consolidation_handle_message(&m) == -1);
    assert(consolidation_module_state()->events_since_last == 2);
    m = text_msg(MSG_TIMER, "event");
    assert(consolidation_handle_message(&m) == -1);
    assert(consolidation_module_state()->events_since_last == 2);

    /* semantic_memory: exact binary payload adds a PROPOSED
     * concept; malformed payloads reject with cache untouched. */
    assert(kg_init() == 0);
    semantic_memory_init(semantic_memory_module_state());
    SemanticConceptMsg concept = {0};
    strcpy(concept.concept, "oak");
    strcpy(concept.category, "tree");
    concept.confidence = 0.9f;
    m = binary_msg(MSG_NOTIFY, &concept, sizeof(concept));
    assert(semantic_memory_handle_message(&m) == 0);
    assert(semantic_memory_module_state()->concept_count == 1);
    const SemanticConcept* found =
        semantic_memory_find_concept(semantic_memory_module_state(), "oak");
    assert(found != NULL);
    assert(strcmp(found->category, "tree") == 0);
    Assertion assertions[4];
    int n = kg_assert_query_all("oak", "is_a", "tree", -1, assertions, 4);
    assert(n == 1);
    assert(assertions[0].status == ASSERT_PROPOSED);
    concept.confidence = 1.5f;
    m = binary_msg(MSG_NOTIFY, &concept, sizeof(concept));
    assert(semantic_memory_handle_message(&m) == -1);
    concept.confidence = NAN;
    m = binary_msg(MSG_NOTIFY, &concept, sizeof(concept));
    assert(semantic_memory_handle_message(&m) == -1);
    concept.confidence = 0.5f;
    concept.concept[sizeof(concept.concept) - 1] = 'x'; /* no NUL */
    m = binary_msg(MSG_NOTIFY, &concept, sizeof(concept));
    assert(semantic_memory_handle_message(&m) == -1);
    memset(concept.concept, 0, sizeof(concept.concept));
    strcpy(concept.concept, "pine");
    concept.category[10] = 'x'; /* nonzero padding */
    m = binary_msg(MSG_NOTIFY, &concept, sizeof(concept));
    assert(semantic_memory_handle_message(&m) == -1);
    assert(semantic_memory_module_state()->concept_count == 1);
    m = binary_msg(MSG_NOTIFY, &concept, sizeof(concept) - 1);
    assert(semantic_memory_handle_message(&m) == -1);
    m = binary_msg(MSG_REQUEST, &concept, sizeof(concept));
    assert(semantic_memory_handle_message(&m) == -1);
    assert(semantic_memory_module_state()->concept_count == 1);

    /* snapshot: exact binary payload defines the descriptor. */
    snapshot_init(snapshot_module_state());
    SnapshotDefineMsg define = {0};
    define.id = 7;
    strcpy(define.name, "before-experiment");
    define.blob[0] = 0xAB;
    define.blob[1] = 0xCD;
    define.blob_size = 2;
    m = binary_msg(MSG_NOTIFY, &define, sizeof(define));
    assert(snapshot_handle_message(&m) == 0);
    const SnapshotDescriptor* descriptor =
        snapshot_descriptor(snapshot_module_state());
    assert(descriptor != NULL);
    assert(descriptor->id == 7);
    assert(strcmp(descriptor->name, "before-experiment") == 0);
    assert(descriptor->blob_size == 2);
    assert(descriptor->blob[0] == 0xAB && descriptor->blob[1] == 0xCD);
    define.id = 0;
    m = binary_msg(MSG_NOTIFY, &define, sizeof(define));
    assert(snapshot_handle_message(&m) == -1);
    define.id = 8;
    define.blob_size = SNAPSHOT_MSG_BLOB_MAX + 1;
    m = binary_msg(MSG_NOTIFY, &define, sizeof(define));
    assert(snapshot_handle_message(&m) == -1);
    define.blob_size = 2;
    define.blob[5] = 0xFF; /* nonzero padding past blob_size */
    m = binary_msg(MSG_NOTIFY, &define, sizeof(define));
    assert(snapshot_handle_message(&m) == -1);
    assert(snapshot_descriptor(snapshot_module_state())->id == 7);
    m = binary_msg(MSG_BROADCAST, &define, sizeof(define));
    assert(snapshot_handle_message(&m) == -1);

    /* snapshots: appends; duplicate id and full table reject. */
    snapshots_init(snapshots_module_state());
    memset(&define, 0, sizeof(define));
    define.id = 3;
    strcpy(define.name, "checkpoint-a");
    define.blob_size = 0;
    m = binary_msg(MSG_NOTIFY, &define, sizeof(define));
    assert(snapshots_handle_message(&m) == 0);
    assert(snapshots_count(snapshots_module_state()) == 1);
    assert(snapshots_get(snapshots_module_state(), 3) != NULL);
    /* Explicit id advances next_id past itself. */
    assert(snapshots_module_state()->next_id == 4);
    assert(snapshots_handle_message(&m) == -1); /* duplicate id */
    assert(snapshots_count(snapshots_module_state()) == 1);
    define.id = -1;
    m = binary_msg(MSG_NOTIFY, &define, sizeof(define));
    assert(snapshots_handle_message(&m) == -1);
    assert(snapshots_count(snapshots_module_state()) == 1);
    for (int i = snapshots_count(snapshots_module_state());
         i < SNAPSHOTS_MAX; i++) {
        SnapshotDescriptor filler = {0};
        filler.id = 1000 + i;
        strcpy(filler.name, "filler");
        assert(snapshots_add(snapshots_module_state(), &filler) >= 0);
    }
    define.id = 9999;
    m = binary_msg(MSG_NOTIFY, &define, sizeof(define));
    assert(snapshots_handle_message(&m) == -1);
    assert(snapshots_count(snapshots_module_state()) == SNAPSHOTS_MAX);

    printf("test_memory_handlers: all assertions passed\n");
    return 0;
}
